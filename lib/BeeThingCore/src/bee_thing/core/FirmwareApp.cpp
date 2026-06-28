#include "bee_thing/core/FirmwareApp.h"

#include <utility>

#include "bee_thing/core/MessageId.h"

namespace bee_thing {

FirmwareApp::FirmwareApp(
    Sensor* const* sensors,
    std::size_t sensorCount,
    Transport& transport,
    DeviceInfo device,
    std::string messagePrefix,
    std::uint32_t bootCount
)
    : sensors_(sensors),
      sensorCount_(sensorCount),
      transport_(transport),
      device_(std::move(device)),
      messagePrefix_(std::move(messagePrefix)),
      bootCount_(bootCount),
      sequence_(0) {}

bool FirmwareApp::begin() {
  bool ok = transport_.begin();
  for (std::size_t index = 0; index < sensorCount_; ++index) {
    ok = sensors_[index]->begin() && ok;
  }
  return ok;
}

FirmwareRunResult FirmwareApp::runOnce() {
  ReadingSet readings;

  // Read every configured sensor and merge their normalized measurements.
  for (std::size_t index = 0; index < sensorCount_; ++index) {
    SensorResult result = sensors_[index]->read();
    if (!result.ok) {
      return FirmwareRunResult{false, result.error, TransportResult::failed("not sent")};
    }
    readings.mergeFrom(result.readings);
  }

  // Nothing useful was measured, so skip transport delivery.
  if (!readings.hasAnyMeasurement()) {
    return FirmwareRunResult{false, "no measurement available", TransportResult::failed("not sent")};
  }

  // We have at least one measurement: wrap it and send it through the transport.
  ++sequence_;
  MeasurementEnvelope envelope{
      "1",
      buildMessageId(messagePrefix_, bootCount_, sequence_),
      device_,
      readings,
  };
  TransportResult transportResult = transport_.send(envelope);
  return FirmwareRunResult{transportResult.ok, transportResult.error, transportResult};
}

}  // namespace bee_thing
