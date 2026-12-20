#include <DS1307RamJournal.h>
DS1307RamJournal device;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(100000);
}

// Read-only by default. Enable only if all 56 RAM bytes are yours to use.
constexpr bool ALLOW_WRITE = false;
void loop() {
  using Result = DS1307RamJournal::Result;
  static bool attempted = false;
  if (ALLOW_WRITE && !attempted) {
    attempted = true;
    const uint8_t value[] = {1, 2, 3};
    if (device.save(value, sizeof value) != Result::Ok) Serial.println("Write failed");
  }
  DS1307RamJournal::Record rec;
  Result result = device.load(rec);
  if (result == Result::Ok) {
    Serial.printf("Record (%u bytes)", rec.size);
    for (int i=0; i<rec.size; ++i) Serial.printf(" %02X", rec.data[i]);
    Serial.println();
  } else Serial.println(result == Result::IoError ? "Bus error" : "Empty or damaged");
  delay(5000);
}
