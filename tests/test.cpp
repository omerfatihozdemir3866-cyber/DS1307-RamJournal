#include <DS1307RamJournal.h>
#include <assert.h>
#include <stdio.h>
TwoWire Wire;
int main() {
  Wire.address=0x68;
  DS1307RamJournal device;
  auto r=Wire.regs;
  using R = DS1307RamJournal::Result;
  DS1307RamJournal::Record rec;
  for (int i=0;i<8;++i) r[i]=0x55;
  assert(device.load(rec)==R::EmptyOrCorrupt);
  uint8_t buf[24]={};
  assert(device.save(buf,24)==R::BadArgument && device.save(nullptr,1)==R::BadArgument);
  for (int i=0;i<260;++i) {
    buf[22]=uint8_t(i);
    assert(device.save(buf,23)==R::Ok);
    assert(device.load(rec)==R::Ok && rec.size==23 && rec.data[22]==uint8_t(i));
  }
  for (int n=1;n<=3;++n) {
    Wire.failAt=Wire.writes+n;
    assert(device.save(buf,1)==R::IoError);
    assert(device.load(rec)==R::Ok && rec.data[22]==3);
  }
  Wire.failAt=-1;
  assert(device.save(buf,1)==R::Ok);
  r[11]^=1;
  assert(device.load(rec)==R::Ok && rec.data[22]==3);
  assert(device.save(nullptr,0)==R::Ok && device.load(rec)==R::Ok && rec.size==0);
  for (int i=0;i<8;++i) assert(r[i]==0x55);
  Wire.shortRead=true; assert(device.load(rec)==R::IoError);
  Wire.nack=true; assert(device.save(buf,1)==R::IoError);
  puts("DS1307RamJournal simulation passed");
}
