#include <FastLED.h>

// ============================================================================
// CONFIGURATION
// ============================================================================

// LED Strip Configuration
#define LED_PIN 5
// #define NUM_LEDS 60  // Change to 597 for full production strip
#define NUM_LEDS 658
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB
#define BRIGHTNESS 255

// Button Configuration
#define BUTTON_FORWARD_PIN 2
#define BUTTON_BACK_PIN 3
#define DEBOUNCE_DELAY 50

// Section Configuration (6 sections of 10 LEDs each)
#define NUM_SECTIONS 6
// #define SECTION_SIZE 10
#define SECTION_SIZE 100

struct Section {
  uint16_t start;
  uint16_t end;
};

const Section sections[NUM_SECTIONS] = {
  {0,   119},  // Section 1 (120 LEDs)
  {120, 227},  // Section 2 (108 LEDs)
  {228, 334},  // Section 3 (107 LEDs)
  {335, 442},  // Section 4 (108 LEDs)
  {443, 549},  // Section 5 (107 LEDs)
  {550, 657}   // Section 6 (102 LEDs)
};

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

CRGB leds[NUM_LEDS];

// Button state management
struct ButtonState {
  uint8_t current;
  uint8_t last;
  unsigned long lastDebounceTime;
};

ButtonState forwardButton = {HIGH, HIGH, 0};
ButtonState backButton = {HIGH, HIGH, 0};

// Color scheme management
uint8_t currentScheme = 0;
const uint8_t NUM_SCHEMES = 45;  // Total number of schemes (0-40)

// Effect state variables
struct EffectState {
  unsigned long lastUpdateTime;
  uint8_t currentSection;
  uint8_t brightness;
  int8_t fadeDirection;
  uint8_t sectionStates;
};

EffectState effectState = {0, 0, 0, 1, 0b00111111};

// ============================================================================
// SETUP
// ============================================================================

void setup() {
  // Initialize LED strip
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.clear();
  
  // Initialize button pins with internal pull-up resistors
  pinMode(BUTTON_FORWARD_PIN, INPUT_PULLUP);
  pinMode(BUTTON_BACK_PIN, INPUT_PULLUP);
  
  // Optional: Initialize serial for debugging
  // Serial.begin(9600);
  
  // Set initial colors
  updateColors();
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
  handleButtons();
  
    if (currentScheme == 6 || currentScheme == 16 || currentScheme == 33 || currentScheme == 44) {
      loopEffect();
    } else if (currentScheme == 35) {
      flickeringEffect();
    } else if (currentScheme == 42) {
      multiColorScheme();
    } else if (currentScheme == 41){
      flashEffect();
    }
}

// ============================================================================
// BUTTON HANDLING
// ============================================================================

void handleButtons() {
  handleButton(BUTTON_FORWARD_PIN, forwardButton, true);
  handleButton(BUTTON_BACK_PIN, backButton, false);
}

void handleButton(uint8_t pin, ButtonState &state, bool forward) {
  int reading = digitalRead(pin);
  
  // Check if button state changed
  if (reading != state.last) {
    state.lastDebounceTime = millis();
  }
  
  // Debounce logic
  if ((millis() - state.lastDebounceTime) > DEBOUNCE_DELAY) {
    if (reading != state.current) {
      state.current = reading;
      
      // Button pressed (LOW because of pull-up resistor)
      if (state.current == LOW) {
        changeScheme(forward);
      }
    }
  }
  
  state.last = reading;
}

void changeScheme(bool forward) {
  if (forward) {
    currentScheme = (currentScheme + 1) % NUM_SCHEMES;
  } else {
    currentScheme = (currentScheme == 0) ? NUM_SCHEMES - 1 : currentScheme - 1;
  }
  
  // Reset effect state when changing schemes
  effectState.lastUpdateTime = 0;
  effectState.currentSection = 0;
  effectState.brightness = 0;
  effectState.fadeDirection = 1;
  
  updateColors();
}

// ============================================================================
// COLOR SCHEME UPDATES
// ============================================================================

void updateColors() {
  // Lookup table for simpler schemes (reduces switch statement size)
  const uint8_t simpleSchemes[] = {
    5,  // 0: OFF
    1,  // 1: YELLOW
    3,  // 2: BLUE
    4,  // 3: ORANGE
    0,  // 4: GREEN
    2,  // 5: RED
    -1, // 6: Loop effect (handled separately)
    5,  // 7: OFF
    0,  // 8: GREEN
    3,  // 9: BLUE
    2,  // 10: RED
    3,  // 11: BLUE
    4,  // 12: ORANGE
    2,  // 13: RED
    4,  // 14: ORANGE
    5,  // 15: OFF

    // NEW
    -1, // 16: Loop effect
    2,  // 17: RED
    5,  // 18: OFF

    1,  // 19: YELLOW
    4,  // 20: ORANGE
    3,  // 21: BLUE
    1,  // 22: YELLOW
    2,  // 23: RED
    1,  // 24: YELLOW
    4,  // 25: ORANGE
    0,  // 26: GREEN
    2,  // 27: RED
    3,  // 28: BLUE
    1,  // 29: YELLOW
    0,  // 30: GREEN
    3,  // 31: BLUE
    5,  // 32: OFF
    -1, // 33: Loop Effect
    2,  // 34: RED
    -1, // 35: Flickering effect
    5,  // 36: OFF
    1,  // 37: YELLOW
    2,  // 38: RED
    3,  // 39: BLUE
    5,  // 40: OFF
    6,  // 41: Flash Effect
    -1, // 42: Solid Colours
    5,  // 43: OFF
    -1, // 44: Loop effect
  };
  
  // Handle special effect schemes
  if (currentScheme == 6 || currentScheme == 16 || currentScheme == 33 || currentScheme == 44) {
    loopEffect();
    return;
  } else if (currentScheme == 35) {
    flickeringEffect();
    return;
  } else if (currentScheme == 42) {
    multiColorScheme();
    return;
  } else if (currentScheme == 41){
    flashEffect();
    return;
  }
  
  
  // Handle simple color schemes
  if (currentScheme < sizeof(simpleSchemes)) {
    fillColour(simpleSchemes[currentScheme]);
    FastLED.show();
  }
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

void fillSection(uint16_t startLED, uint16_t endLED, CRGB color) {
  for (uint16_t i = startLED; i <= endLED; i++) {
    leds[i] = color;
  }
}

void fillAllSections(CRGB color) {
  fill_solid(leds, NUM_LEDS, color);
}

void fillSectionByIndex(uint8_t sectionIndex, CRGB color) {
  if (sectionIndex < NUM_SECTIONS) {
    fillSection(sections[sectionIndex].start, sections[sectionIndex].end, color);
  }
}

// ============================================================================
// COLOR FILL PATTERNS
// ============================================================================

void fillColour(uint8_t colour) {
  // Pattern definitions: which sections to light for each color
  const CRGB colorMap[] = {
    CRGB::Green,      // 0
    CRGB::Yellow,     // 1
    CRGB::Red,        // 2
    CRGB::Blue,       // 3
    CRGB::DarkOrange, // 4
    CRGB::Black,      // 5
    CRGB::White       // 6
  };
  
  // Section patterns: 1 = light up, 0 = turn off
  const uint8_t patterns[7][6] = {
    // S1  S2  S3  S4  S5  S6
    {1,  1,  0,  0,  0,  0},  // GREEN
    {1,  0,  1,  0,  0,  0},  // YELLOW
    {1,  0,  0,  1,  0,  0},  // RED
    {1,  0,  0,  0,  1,  0},  // BLUE
    {1,  0,  0,  0,  0,  1},  // ORANGE
    {0,  0,  0,  0,  0,  0},  // BLACK (all off)
    {1,  1,  1,  1,  1,  1}   // WHITE (all on)
  };
  
  if (colour >= 7) return;
  
  CRGB selectedColor = colorMap[colour];
  
  for (uint8_t i = 0; i < NUM_SECTIONS; i++) {
    CRGB sectionColor = patterns[colour][i] ? selectedColor : CRGB::Black;
    fillSectionByIndex(i, sectionColor);
  }
}

// ============================================================================
// VISUAL EFFECTS
// ============================================================================

void flickeringEffect() {
  static const CRGB sectionColors[6] = {
    CRGB::White, CRGB::Green, CRGB::Yellow, 
    CRGB::Red, CRGB::Blue, CRGB::DarkOrange
  };
  
  unsigned long currentTime = millis();
  
  // Random flicker timing for broken light effect
  if (currentTime - effectState.lastUpdateTime > random(50, 300)) {
    effectState.lastUpdateTime = currentTime;
    
    // Randomly toggle sections on/off (30% chance per section)
    for (uint8_t i = 0; i < NUM_SECTIONS; i++) {
      if (random(0, 100) < 30) {
        effectState.sectionStates ^= (1 << i);  // Toggle bit
      }
    }
  }
  
  // Apply the states to LED sections
  for (uint8_t i = 0; i < NUM_SECTIONS; i++) {
    CRGB color = (effectState.sectionStates & (1 << i)) ? sectionColors[i] : CRGB::Black;
    fillSectionByIndex(i, color);
  }
  
  FastLED.show();
}

void loopEffect() {
  static const CRGB loopColors[6] = {
    CRGB::White, CRGB::Green, CRGB::Yellow,
    CRGB::Red, CRGB::Blue, CRGB::DarkOrange
  };
  
  unsigned long currentTime = millis();
  const uint16_t LOOP_INTERVAL = 500;  // Time per section in milliseconds
  
  // Switch to next section
  if (currentTime - effectState.lastUpdateTime > LOOP_INTERVAL) {
    effectState.lastUpdateTime = currentTime;
    effectState.currentSection = (effectState.currentSection + 1) % NUM_SECTIONS;
  }
  
  // Turn off all sections first
  fillAllSections(CRGB::Black);
  
  // Light up current section
  fillSectionByIndex(effectState.currentSection, loopColors[effectState.currentSection]);
  
  FastLED.show();
}

void flashEffect() {
  // Slow fading effect - all lights fade in and out together
  unsigned long currentTime = millis();
  const uint8_t UPDATE_INTERVAL = 15;   // Update more frequently for smoother fade
  const uint8_t FADE_STEP = 1;          // Smaller step = slower, smoother fade
  
  // Update brightness
  if (currentTime - effectState.lastUpdateTime > UPDATE_INTERVAL) {
    effectState.lastUpdateTime = currentTime;
    
    effectState.brightness += effectState.fadeDirection * FADE_STEP;
    
    // Reverse direction at endpoints
    if (effectState.brightness >= 255) {
      effectState.brightness = 255;
      effectState.fadeDirection = -1;
    } else if (effectState.brightness <= 0) {
      effectState.brightness = 0;
      effectState.fadeDirection = 1;
    }
    
    // Apply gamma correction for perceptually linear fade
    uint8_t gammaCorrected = dim8_raw(effectState.brightness);
    
    // Set all LEDs to white with current brightness
    CRGB color = CRGB::White;
    color.nscale8(gammaCorrected);
    
    fillAllSections(color);
    FastLED.show();
  }
}

void multiColorScheme() {
  // All sections on with unique colors
  // Section 1: White, 2: Green, 3: Yellow, 4: Red, 5: Blue, 6: Orange
  fillSectionByIndex(0, CRGB::White);
  fillSectionByIndex(1, CRGB::Green);
  fillSectionByIndex(2, CRGB::Yellow);
  fillSectionByIndex(3, CRGB::Red);
  fillSectionByIndex(4, CRGB::Blue);
  fillSectionByIndex(5, CRGB::DarkOrange);
  
  FastLED.show();
}
