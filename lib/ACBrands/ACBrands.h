#ifndef AC_BRANDS_H
#define AC_BRANDS_H

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRrecv.h>
#include <IRutils.h>

// AC Brand definitions
enum class ACBrandType {
  LG,
  SAMSUNG,
  PANASONIC,
  DAIKIN,
  MITSUBISHI,
  TOSHIBA,
  FUJITSU,
  HAIER,
  HITACHI,
  CARRIER,
  WHIRLPOOL,
  GENERAL,
  UNKNOWN
};

// AC Command types
enum class ACCommand {
  POWER_ON,
  POWER_OFF,
  TEMP_UP,
  TEMP_DOWN,
  MODE_COOL,
  MODE_HEAT,
  MODE_AUTO,
  MODE_DRY,
  MODE_FAN,
  FAN_LOW,
  FAN_MED,
  FAN_HIGH,
  FAN_AUTO,
  SWING_ON,
  SWING_OFF,
  TIMER_ON,
  TIMER_OFF
};

// IR Code structure
struct IRCodeData {
  ACBrandType brand;
  ACCommand command;
  decode_type_t protocol;
  uint64_t value;
  uint16_t bits;
  uint16_t* rawData;
  uint16_t rawDataLength;
  String description;
};

class ACBrands {
public:
  ACBrands();
  
  // Brand detection
  ACBrandType detectBrand(decode_type_t protocol);
  String brandToString(ACBrandType brand);
  String commandToString(ACCommand command);
  
  // IR Code management
  bool saveIRCode(IRCodeData code);
  IRCodeData* getIRCode(ACBrandType brand, ACCommand command);
  bool sendIRCode(IRsend& irsend, ACBrandType brand, ACCommand command);
  
  // Raw IR handling
  bool sendRawIR(IRsend& irsend, uint16_t* rawData, uint16_t length);
  String rawDataToString(uint16_t* rawData, uint16_t length);
  
  // Brand-specific functions
  bool sendLGCommand(IRsend& irsend, ACCommand command, uint8_t temp = 24);
  bool sendSamsungCommand(IRsend& irsend, ACCommand command, uint8_t temp = 24);
  bool sendPanasonicCommand(IRsend& irsend, ACCommand command, uint8_t temp = 24);
  bool sendDaikinCommand(IRsend& irsend, ACCommand command, uint8_t temp = 24);
  
  // Utility functions
  bool isACProtocol(decode_type_t protocol);
  uint8_t getDefaultFrequency(ACBrandType brand);
  
private:
  static const int MAX_STORED_CODES = 100;
  IRCodeData storedCodes[MAX_STORED_CODES];
  int storedCodeCount;
  
  // Helper functions
  decode_type_t brandToProtocol(ACBrandType brand);
  ACCommand detectCommand(uint64_t value, ACBrandType brand);
};

// Global AC brand mappings
extern const struct ACBrandMapping {
  ACBrandType brand;
  decode_type_t protocol;
  const char* name;
  uint8_t frequency;
} AC_BRAND_MAP[];

extern const int AC_BRAND_MAP_SIZE;

#endif // AC_BRANDS_H