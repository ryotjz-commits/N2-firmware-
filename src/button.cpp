#include "button.h"
#include "config.h"
#include "relay.h"
Button button;
void Button::begin(){ for(uint8_t i=0;i<4;i++){ pinMode(BUTTON_PINS[i],INPUT_PULLUP); raw[i]=stable[i]=digitalRead(BUTTON_PINS[i]); changed[i]=millis(); } }
void Button::update(){ uint32_t now=millis(); for(uint8_t i=0;i<4;i++){ bool v=digitalRead(BUTTON_PINS[i]); if(v!=raw[i]){raw[i]=v;changed[i]=now;} if((now-changed[i])>=BUTTON_DEBOUNCE_MS && stable[i]!=raw[i]){stable[i]=raw[i]; if(stable[i]==LOW) relay.setRelay(i,!relay.getRelay(i),SRC_BUTTON);} } }
