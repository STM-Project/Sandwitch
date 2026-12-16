// Browser adapter for IRremoteESP8266 v2.9.0, LGPL-2.1.
#include "ir_York.h"
#include "IRac.h"
#include "IRutils.h"
#include <cstring>

static uint32_t pulses[8192], hz, count;
static bool failed;

void recordPulse(bool space, uint32_t us, uint32_t frequency) {
  if (!us || failed) return;
  if (!space) {
    if (hz && hz != frequency) failed = true;
    hz = frequency;
  }
  if (!count && space) return;
  if ((count & 1) == space) {
    if (count == 8192) { failed = true; return; }
    pulses[count++] = us;
  } else pulses[count-1] += us;
}

extern "C" {
int lastProtocol() { return kLastDecodeType; }
const char *protocol(int id) {
  static char name[64];
  auto type = static_cast<decode_type_t>(id);
  if (!IRac::isProtocolSupported(type)) return nullptr;
  snprintf(name,sizeof name,"%s",typeToString(type).c_str());
  return name;
}
uint32_t *timings() { return pulses; }
uint32_t carrier() { return hz; }
int generate(int id, int model, int power, int mode, float temp, int fan,
             int swing, int turbo, int econo, int previous) {
  count = hz = 0;
  failed = false;
  IRac ac(0);
  stdAc::state_t s;
  s.protocol = static_cast<decode_type_t>(id);
  s.model = model;
  s.power = power;
  s.mode = static_cast<stdAc::opmode_t>(mode);
  s.degrees = temp;
  s.fanspeed = static_cast<stdAc::fanspeed_t>(fan);
  s.swingv = static_cast<stdAc::swingv_t>(swing);
  s.turbo = turbo;
  s.econo = econo;
  stdAc::state_t before = s;
  before.power = previous;
  before.swingv = stdAc::swingv_t::kOff;
  before.turbo = before.econo = false;
  if (s.protocol == decode_type_t::YORK) {
    IRYorkAc y(0);
    y.begin();
    y.setMode(y.convertMode(s.mode));
    y.setTemp(temp);
    y.setFan(y.convertFan(s.fanspeed));
    y._.Power = power;
    y._.Key1 = 1;
    y.send();
  } else if (!ac.sendAc(s,&before)) return 0;
  if (failed || !count || !hz) return 0;
  return count % 2 ? count : count-1;
}
}
extern "C" const char *variant(int id, int model) {
  static char name[80];
  auto text = irutils::modelToStr(static_cast<decode_type_t>(id),model);
  if (text=="UNKNOWN" || text=="Unknown" || text.empty()) return nullptr;
  snprintf(name,sizeof name,"%s",text.c_str());
  return name;
}
