#include "ACBrands.h"
#include <ir_LG.h>
#include <ir_Samsung.h>
#include <ir_Panasonic.h>
#include <ir_Daikin.h>
#include <ir_Mitsubishi.h>
#include <ir_Toshiba.h>

// AC Brand mapping table
const ACBrandMapping AC_BRAND_MAP[] = {
  {ACBrandType::LG, decode_type_t::LG, "LG", 38},
  {ACBrandType::LG, decode_type_t::LG2, "LG2", 38},
  {ACBrandType::SAMSUNG, decode_type_t::SAMSUNG_AC, "Samsung", 38},
  {ACBrandType::SAMSUNG, decode_type_t::SAMSUNG36, "Samsung36", 38},
  {ACBrandType::PANASONIC, decode_type_t::PANASONIC_AC, "Panasonic", 38},
  {ACBrandType::DAIKIN, decode_type_t::DAIKIN, "Daikin", 38},
  {ACBrandType::DAIKIN, decode_type_t::DAIKIN2, "Daikin2", 38},
  {ACBrandType::DAIKIN, decode_type_t::DAIKIN216, "Daikin216", 38},
  {ACBrandType::MITSUBISHI, decode_type_t::MITSUBISHI_AC, "Mitsubishi", 38},
  {ACBrandType::MITSUBISHI, decode_type_t::MITSUBISHI136, "Mitsubishi136", 38},
  {ACBrandType::TOSHIBA, decode_type_t::TOSHIBA_AC, "Toshiba", 38},
  {ACBrandType::FUJITSU, decode_type_t::FUJITSU_AC, "Fujitsu", 38},
  {ACBrandType::HAIER, decode_type_t::HAIER_AC, "Haier", 38},
  {ACBrandType::HITACHI, decode_type_t::HITACHI_AC1, "Hitachi", 38},
  {ACBrandType::CARRIER, decode_type_t::CARRIER_AC, "Carrier", 38},
  {ACBrandType::WHIRLPOOL, decode_type_t::WHIRLPOOL_AC, "Whirlpool", 38}
};

const int AC_BRAND_MAP_SIZE = sizeof(AC_BRAND_MAP) / sizeof(ACBrandMapping);

ACBrands::ACBrands() : storedCodeCount(0) {
  // Initialize stored codes array
  for (int i = 0; i < MAX_STORED_CODES; i++) {
    storedCodes[i].rawData = nullptr;
  }
}

ACBrandType ACBrands::detectBrand(decode_type_t protocol) {
  for (int i = 0; i < AC_BRAND_MAP_SIZE; i++) {
    if (AC_BRAND_MAP[i].protocol == protocol) {
      return AC_BRAND_MAP[i].brand;
    }
  }
  return ACBrandType::UNKNOWN;
}

String ACBrands::brandToString(ACBrandType brand) {
  for (int i = 0; i < AC_BRAND_MAP_SIZE; i++) {
    if (AC_BRAND_MAP[i].brand == brand) {
      return String(AC_BRAND_MAP[i].name);
    }
  }
  return "Unknown";
}

String ACBrands::commandToString(ACCommand command) {
  switch (command) {
    case ACCommand::POWER_ON: return "POWER_ON";
    case ACCommand::POWER_OFF: return "POWER_OFF";
    case ACCommand::TEMP_UP: return "TEMP_UP";
    case ACCommand::TEMP_DOWN: return "TEMP_DOWN";
    case ACCommand::MODE_COOL: return "MODE_COOL";
    case ACCommand::MODE_HEAT: return "MODE_HEAT";
    case ACCommand::MODE_AUTO: return "MODE_AUTO";
    case ACCommand::MODE_DRY: return "MODE_DRY";
    case ACCommand::MODE_FAN: return "MODE_FAN";
    case ACCommand::FAN_LOW: return "FAN_LOW";
    case ACCommand::FAN_MED: return "FAN_MED";
    case ACCommand::FAN_HIGH: return "FAN_HIGH";
    case ACCommand::FAN_AUTO: return "FAN_AUTO";
    case ACCommand::SWING_ON: return "SWING_ON";
    case ACCommand::SWING_OFF: return "SWING_OFF";
    case ACCommand::TIMER_ON: return "TIMER_ON";
    case ACCommand::TIMER_OFF: return "TIMER_OFF";
    default: return "UNKNOWN";
  }
}

bool ACBrands::saveIRCode(IRCodeData code) {
  if (storedCodeCount >= MAX_STORED_CODES) {
    Serial.println("Storage full! Cannot save more IR codes.");
    return false;
  }
  
  storedCodes[storedCodeCount] = code;
  storedCodeCount++;
  
  Serial.println("IR Code saved: " + brandToString(code.brand) + " - " + commandToString(code.command));
  return true;
}

IRCodeData* ACBrands::getIRCode(ACBrandType brand, ACCommand command) {
  for (int i = 0; i < storedCodeCount; i++) {
    if (storedCodes[i].brand == brand && storedCodes[i].command == command) {
      return &storedCodes[i];
    }
  }
  return nullptr;
}

bool ACBrands::sendIRCode(IRsend& irsend, ACBrandType brand, ACCommand command) {
  IRCodeData* code = getIRCode(brand, command);
  if (code == nullptr) {
    Serial.println("IR Code not found for " + brandToString(brand) + " - " + commandToString(command));
    return false;
  }
  
  if (code->rawData != nullptr) {
    // Send raw data
    irsend.sendRaw(code->rawData, code->rawDataLength, getDefaultFrequency(brand));
  } else {
    // Send encoded data
    irsend.send(code->protocol, code->value, code->bits);
  }
  
  Serial.println("Sent IR Code: " + brandToString(brand) + " - " + commandToString(command));
  return true;
}

bool ACBrands::sendRawIR(IRsend& irsend, uint16_t* rawData, uint16_t length) {
  if (rawData == nullptr || length == 0) {
    return false;
  }
  
  irsend.sendRaw(rawData, length, 38); // Default 38kHz
  return true;
}

String ACBrands::rawDataToString(uint16_t* rawData, uint16_t length) {
  String result = "[";
  for (uint16_t i = 0; i < length; i++) {
    result += String(rawData[i]);
    if (i < length - 1) result += ",";
  }
  result += "]";
  return result;
}

bool ACBrands::sendLGCommand(IRsend& irsend, ACCommand command, uint8_t temp) {
  // LG-specific command implementation
  switch (command) {
    case ACCommand::POWER_ON:
      // Send LG power on command
      irsend.send(decode_type_t::LG, 0x8800A0F, 28);
      break;
    case ACCommand::POWER_OFF:
      // Send LG power off command
      irsend.send(decode_type_t::LG, 0x88C0051, 28);
      break;
    default:
      Serial.println("LG command not implemented: " + commandToString(command));
      return false;
  }
  return true;
}

bool ACBrands::sendSamsungCommand(IRsend& irsend, ACCommand command, uint8_t temp) {
  // Samsung-specific command implementation
  switch (command) {
    case ACCommand::POWER_ON:
      // Send Samsung power on command
      irsend.send(decode_type_t::SAMSUNG_AC, 0x02B20DF00000000E, 64);
      break;
    case ACCommand::POWER_OFF:
      // Send Samsung power off command
      irsend.send(decode_type_t::SAMSUNG_AC, 0x02A20DF00000000C, 64);
      break;
    default:
      Serial.println("Samsung command not implemented: " + commandToString(command));
      return false;
  }
  return true;
}

bool ACBrands::sendPanasonicCommand(IRsend& irsend, ACCommand command, uint8_t temp) {
  // Panasonic-specific command implementation
  switch (command) {
    case ACCommand::POWER_ON:
      // Send Panasonic power on command
      irsend.send(decode_type_t::PANASONIC_AC, 0x220240000610600C, 64);
      break;
    case ACCommand::POWER_OFF:
      // Send Panasonic power off command
      irsend.send(decode_type_t::PANASONIC_AC, 0x220240000610600D, 64);
      break;
    default:
      Serial.println("Panasonic command not implemented: " + commandToString(command));
      return false;
  }
  return true;
}

bool ACBrands::sendDaikinCommand(IRsend& irsend, ACCommand command, uint8_t temp) {
  // Daikin-specific command implementation
  // Note: Daikin has more complex protocol, this is simplified
  switch (command) {
    case ACCommand::POWER_ON:
      // Send Daikin power on command (simplified)
      irsend.send(decode_type_t::DAIKIN, 0x11DA2700000049, 48);
      break;
    case ACCommand::POWER_OFF:
      // Send Daikin power off command (simplified)
      irsend.send(decode_type_t::DAIKIN, 0x11DA2700000048, 48);
      break;
    default:
      Serial.println("Daikin command not implemented: " + commandToString(command));
      return false;
  }
  return true;
}

bool ACBrands::isACProtocol(decode_type_t protocol) {
  for (int i = 0; i < AC_BRAND_MAP_SIZE; i++) {
    if (AC_BRAND_MAP[i].protocol == protocol) {
      return true;
    }
  }
  return false;
}

uint8_t ACBrands::getDefaultFrequency(ACBrandType brand) {
  for (int i = 0; i < AC_BRAND_MAP_SIZE; i++) {
    if (AC_BRAND_MAP[i].brand == brand) {
      return AC_BRAND_MAP[i].frequency;
    }
  }
  return 38; // Default 38kHz
}

decode_type_t ACBrands::brandToProtocol(ACBrandType brand) {
  for (int i = 0; i < AC_BRAND_MAP_SIZE; i++) {
    if (AC_BRAND_MAP[i].brand == brand) {
      return AC_BRAND_MAP[i].protocol;
    }
  }
  return decode_type_t::UNKNOWN;
}

ACCommand ACBrands::detectCommand(uint64_t value, ACBrandType brand) {
  // This would contain brand-specific logic to detect commands
  // For now, return unknown
  return ACCommand::POWER_ON; // Placeholder
}