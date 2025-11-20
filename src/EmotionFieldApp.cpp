// import Cinder and GL renderer & file i/o
#include <fstream>

#include "cinder/app/App.h"
#include "cinder/app/RendererGl.h"
// OpenGL drawing helpers
#include "cinder/gl/gl.h"
// perlin noise
#include "cinder/Perlin.h"

#include "cinder/Utilities.h"

using namespace ci;
using namespace ci::app;

// Convert HSV to RGB (CInder uses it)
static Color hsv(float hDeg, float s, float v) {
    float h = fmodf(hDeg, 360.0f) / 60.0f;  // map [0,360) -> [0,6)
    int   i = int(floor(h)); // sector
    float f = h - i; // fractional part within sector
    float p = v * (1 - s);
    float q = v * (1 - s * f);
    float t = v * (1 - s * (1 - f));

    float r;
    float g;
    float b;
    switch (i) {
        case 0: 
            r = v; 
            g = t; 
            b = p;
            break;
        case 1:
            r = q; 
            g = v; 
            b = p; 
            break;
        case 2: 
            r = p; 
            g = v; 
            b = t; 
            break;
        case 3: 
            r = p; 
            g = q; 
            b = v; 
            break;
        case 4: 
            r = t; 
            g = p; 
            b = v; 
            break;
        default: 
            r = v; 
            g = p; 
            b = q; 
            break; // i==5
    }
    return Color(r, g, b);
}

// Interpolate hue angles 
// gives back a hue in [0,360).
//used chat for interpolation help
static float lerpHue(float a, float b, float t) {
    // shortest-arc difference in degrees, shifted to (-180, 180]
    float d = fmodf((b - a + 540.0f), 360.0f) - 180.0f;
    // step along that arc and wrap back [0,360)
    return fmodf(a + d * t + 360.0f, 360.0f);
}

class EmotionFieldApp : public App {
  public:
    // Run at startup.
    void setup() override {
        setFullScreen(true);
        //alpha blending allows for nicer blends     
        gl::enableAlphaBlending(); 
    }

    // Called ~60x/sec by default. change params over time so everything still moves without outside input just in casse
    void update() override {
        // Simulated timestep
        float dt = 1.0f / 60.0f;
        mTime += dt;

        //placeholders for motion until actual values come in
        // inputs.emotionState = 0.5f + 0.5f * sinf(mTime * 0.35f);
       // inputs.energyCircle = 0.5f + 0.5f * sinf(mTime * 0.57f + 1.2f);
       // inputs.tempo= 0.5f + 0.5f * sinf(mTime * 0.77f + 2.4f);
       // inputs.perlinny= 0.5f + 0.5f * sinf(mTime * 0.23f + 0.4f);
       // inputs.colorsyay= fmodf(50.0f + 110.0f * sinf(mTime * 0.18f), 360.0f);

        // Map those inputs to visual parameters:
        //energyCircle  = max circle size
      /*  mSizeMax    = lmap(inputs.energyCircle,0.0f, 1.0f, 12.0f, 36.0f);
         //emotionState=wiggle amplitude
        mWiggleAmp  = lmap(inputs.emotionState,0.0f, 1.0f,  8.0f, 28.0f);
        // perlinny = noise frequency 
        mNoiseScale = lmap(inputs.perlinny, 0.0f, 1.0f, 0.002f, 0.008f);

        // base hues to use, shifted over time by colorsyay
        hue1 = inputs.colorsyay;
        hue2 = fmodf(hue1 + 128.0f, 360.0f);
        hue3 = fmodf(hue1 + 226.0f, 360.0f);

        // keep it shifting
        hueShift += 0.01f;
*/
        // reads in for emotionState
       /* std::ifstream file("emotionState.txt");
            if(file.good()) {
                float v;
                file >> v;
                inputs.emotionState = v;
            }
        */

            {
        std::ifstream file("emotionState.txt");
        if(file.good()) {
            file >> inputs.emotionState;
            file >> inputs.energyCircle;
            file >> inputs.tempo;
            file >> inputs.perlinny;
            file >> inputs.colorsyay;
        }
    }

    mSizeMax    = lmap(inputs.energyCircle, 0.0f, 1.0f, 12.0f, 36.0f);
    mWiggleAmp  = lmap(inputs.emotionState, 0.0f, 1.0f, 8.0f, 28.0f);
    mNoiseScale = lmap(inputs.perlinny,     0.0f, 1.0f, 0.002f, 0.008f);

    // Set color hues
    hue1 = inputs.colorsyay;
    hue2 = fmodf(hue1 + 128.0f, 360.0f);
    hue3 = fmodf(hue1 + 226.0f, 360.0f);

    hueShift += 0.01f;
    }

    // render frame
    void draw() override {
        // black background
        gl::clear(Color(0, 0, 0)); 

        // even if inpuits stay the same, this helps it move
        float t = 0.5f * (sinf(getElapsedFrames() * 0.01f) + 1.0f); 

        //  helper that returns a color between (hue1 hue2 hue3)
        auto colorAtT = [&](float t01) {
            if (t01 < 0.5f) {
                float tt = lmap(t01, 0.0f, 0.5f, 0.0f, 1.0f);
                return hsv(lerpHue(hue1, hue2, tt), 1.0f, 1.0f);
            } else {
                float tt = lmap(t01, 0.5f, 1.0f, 0.0f, 1.0f);
                return hsv(lerpHue(hue2, hue3, tt), 1.0f, 1.0f);
            }
        };

        // Current window size, called grid of cells
        ivec2 sz = getWindowSize();

        // Tempo changes the wiggle speed so as it gets faster it feels more changed
        float tempoWobble = lmap(inputs.tempo, 0.0f, 1.0f, 0.5f, 2.0f);

        // go through a grid,  draw a circle per cell.
        // circle’s size, offset, and color come from Perlin noise.
        for (int x = 0; x < sz.x; x += cell.x) {
            for (int y = 0; y < sz.y; y += cell.y) {
                
                float n  = 0.5f * (perlin.fBm(vec3(x * mNoiseScale, y * mNoiseScale, hueShift)) + 1.0f); // -> [0,1]
                // Radius scaled w/ noise
                float r  = lmap(n, 0.0f, 1.0f, 0.0f, mSizeMax);
                // Wiggle/offset based on noise (sine/cosine to push perpendicular-ish)
                float dx = sinf(n * float(M_PI)) * mWiggleAmp * tempoWobble;
                float dy = cosf(n * float(M_PI)) * mWiggleAmp * tempoWobble;

                // Subtle per-dot time offset inside the gradient blend
                float tw = 0.12f * n;

                // Set color and make a filled circle
                gl::color(colorAtT(fmodf(t + tw, 1.0f)));
                gl::drawSolidCircle(vec2(x + dx, y + dy), r);
            }
        }
    }

    // cell size controller 
    void keyDown(KeyEvent e) override {
        if (e.getCode() == KeyEvent::KEY_UP) {
            // Bigger grid cells becomes less dots that r bigger
            cell += ivec2(2, 2);
        }
        else if (e.getCode() == KeyEvent::KEY_DOWN) {
            // Smaller grid cells  becomes more dots that are small
            cell = max(cell - ivec2(2, 2), ivec2(4, 4));
        }
    }

  private:
    // these r the variables to feed in from the chat analysis 
    struct ExternalInputs {
        float emotionState = 0.5f;  // controls how things move (wiggle)
        float energyCircle = 0.5f;  // controls circle size based on energy
        float tempo = 0.5f;  // how fast visuals move
        float colorsyay = 50.0f; // base hue to make color scheme off of
        float perlinny = 0.5f;  // controls perlin noise
    } inputs;

    // Noise generator 
    Perlin perlin = Perlin(3);

    // grid cell size
    ivec2  cell = ivec2(20, 20);

    // Live visual parameters mapped from inputs 
    float  mNoiseScale= 0.005f; // noise frequency scale
    float  mSizeMax= 25.0f;  // max circle radius
    float  mWiggleAmp = 20.0f;  // circle offset (center)
    float  hueShift = 0.0f;  
    float  mTime= 0.0f;   // time tjat's happened (seconds-ish)

    // Three hues for a two-stage gradient blend
    float  hue1 = 50.0f;
    float hue2 = 178.0f;
    float hue3 = 276.0f;
};

// WIN32 entry point here, standard running
CINDER_APP(EmotionFieldApp, RendererGl, [](App::Settings* s) {
    //making it look good and fullscreen
    s->setHighDensityDisplayEnabled(); 
    s->setFullScreen(true);            
})
