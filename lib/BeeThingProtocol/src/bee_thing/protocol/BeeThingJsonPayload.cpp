#include "bee_thing/protocol/BeeThingJsonPayload.h"

#include <sstream>
#include <string>

namespace bee_thing {
namespace {

std::string escapeJsonString(const std::string& value) {
  std::ostringstream output;
  for (char character : value) {
    switch (character) {
      case '"':
        output << "\\\"";
        break;
      case '\\':
        output << "\\\\";
        break;
      case '\b':
        output << "\\b";
        break;
      case '\f':
        output << "\\f";
        break;
      case '\n':
        output << "\\n";
        break;
      case '\r':
        output << "\\r";
        break;
      case '\t':
        output << "\\t";
        break;
      default:
        output << character;
        break;
    }
  }
  return output.str();
}

void appendStringField(std::ostringstream& output, const char* name, const std::string& value, bool& first) {
  if (!first) {
    output << ",";
  }
  first = false;
  output << "\"" << name << "\":\"" << escapeJsonString(value) << "\"";
}

void appendNumberField(std::ostringstream& output, const char* name, double value, bool& first) {
  if (!first) {
    output << ",";
  }
  first = false;
  output << "\"" << name << "\":" << value;
}

}  // namespace

std::string buildBeeThingJsonPayload(const MeasurementEnvelope& envelope) {
  std::ostringstream output;
  output << "{";

  bool rootFirst = true;
  appendStringField(output, "schema_version", envelope.schemaVersion, rootFirst);
  appendStringField(output, "message_id", envelope.messageId, rootFirst);

  if (!rootFirst) {
    output << ",";
  }
  output << "\"device\":{";
  bool deviceFirst = true;
  appendStringField(output, "firmware", envelope.device.firmware, deviceFirst);
  appendStringField(output, "hardware", envelope.device.hardwareProfile, deviceFirst);
  if (!deviceFirst) {
    output << ",";
  }
  output << "\"network\":{";
  bool networkFirst = true;
  appendStringField(output, "type", envelope.device.networkType, networkFirst);
  output << "}}";
  rootFirst = false;

  if (!rootFirst) {
    output << ",";
  }
  output << "\"measurements\":{";
  bool measurementFirst = true;
  if (envelope.readings.weightKg.has_value()) {
    appendNumberField(output, "weight_kg", *envelope.readings.weightKg, measurementFirst);
  }
  if (envelope.readings.temperatureC.has_value()) {
    appendNumberField(output, "temperature_c", *envelope.readings.temperatureC, measurementFirst);
  }
  if (envelope.readings.humidityPct.has_value()) {
    appendNumberField(output, "humidity_pct", *envelope.readings.humidityPct, measurementFirst);
  }
  if (envelope.readings.batteryPct.has_value()) {
    appendNumberField(output, "battery_pct", *envelope.readings.batteryPct, measurementFirst);
  }
  if (envelope.readings.batteryVoltageV.has_value()) {
    appendNumberField(output, "battery_voltage_v", *envelope.readings.batteryVoltageV, measurementFirst);
  }
  output << "}}";

  return output.str();
}

}  // namespace bee_thing
