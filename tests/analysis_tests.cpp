#include "analysis.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
using namespace solo;
#define CHECK(x) do { if(!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)
static AnalysisResult sample(ThermalAnalysis &model,const AnalysisConfig &cfg,uint32_t now,float out=60,float in=40,bool good=true) {
    State s; s.boot=1; s.sequence=now/20; s.saved=true; s.sample_age_ms[0]=s.sample_age_ms[1]=0;
    Reading readings[2]={{int16_t(std::round(in*100)),good,now},{int16_t(std::round(out*100)),true,now}};
    s.values=calculate(readings,s.settings,now); return model.update(s,cfg,now);
}
static AnalysisResult run(ThermalAnalysis &model,const AnalysisConfig &cfg) {
    AnalysisResult r; for(uint32_t t=0;t<=400000;t+=1000) r=sample(model,cfg,t); return r;
}
static void stove_phase_tests() {
    AnalysisConfig cfg; cfg.smooth_s=10; cfg.trend_s=60;
    ThermalAnalysis normal; AnalysisResult r;
    // The reported 52.1/46.4 and 52.3/46.6 belong to one heating phase.
    for(uint32_t t=0;t<=1800000;t+=1000) {
        float wave=.3f*std::sin(t/45000.f);
        r=sample(normal,cfg,t,52.2f+wave,46.5f+.1f*std::sin(t/60000.f));
        if(t>=60000) CHECK(r.stove==StovePhase::Heating);
    }
    // A gradual drop alone is still normal heating if the temperature lift remains.
    ThermalAnalysis decliningWater;
    for(uint32_t t=0;t<=1800000;t+=1000) {
        r=sample(decliningWater,cfg,t,55-t/300000.f,49.3f-t/300000.f);
        if(t>=60000) CHECK(r.stove==StovePhase::Heating);
    }
    // Weakening requires long history, both declining, and a smaller/closing lift.
    ThermalAnalysis weakening; bool sawDecline=false;
    for(uint32_t t=0;t<=2400000;t+=1000) {
        r=sample(weakening,cfg,t,50-t/200000.f,45-t/266666.667f);
        if(t<900000) CHECK(r.stove!=StovePhase::Declining);
        sawDecline|=r.stove==StovePhase::Declining;
    }
    CHECK(sawDecline);
    // Crossing a temperature-lift threshold by a tenth of a degree is not recovery.
    for(uint32_t t=2401000;t<=2700000;t+=1000) {
        float out=38-(t-2400000)/600000.f;
        r=sample(weakening,cfg,t,out,out-3-.1f*std::sin(t/30000.f));
        CHECK(r.stove==StovePhase::Declining);
    }
    for(uint32_t t=2701000;t<=3000000;t+=1000)
        r=sample(weakening,cfg,t,37.5f+(t-2700000)/30000.f,34.5f);
    CHECK(r.stove==StovePhase::Heating);
    ThermalAnalysis cold; r=sample(cold,cfg,0,24,24);
    for(uint32_t t=1000;t<=240000;t+=1000) r=sample(cold,cfg,t,24,24);
    CHECK(r.stove==StovePhase::Cold);
    // Initial warm-up is possible before the water exceeds the cold-temperature band.
    for(uint32_t t=241000;t<=360000;t+=1000) r=sample(cold,cfg,t,24+(t-240000)/60000.f,24);
    CHECK(r.stove==StovePhase::Warming && r.outlet<30);
    ThermalAnalysis residual;
    for(uint32_t t=0;t<=300000;t+=1000) r=sample(residual,cfg,t,32,31.5);
    CHECK(r.stove==StovePhase::Warm); // no claim that the unmeasured pump has stopped
    r=sample(residual,cfg,301000,32,31.5,false);
    CHECK(r.stove==StovePhase::Unknown && std::isnan(r.long_outlet_rate));
    r=sample(residual,cfg,302000,32,31.5);
    CHECK(r.stove==StovePhase::Unknown && r.stove_history_s==0);
}
static void transition_tests() {
    AnalysisConfig cfg; cfg.smooth_s=10; cfg.trend_s=60;
    cfg.flow_model_enabled=1; cfg.flow_bias=10; cfg.hold_s=0;
    cfg.heat_model_enabled=1; cfg.reference_rate=1; cfg.loss_per_min=.01f;
    ThermalAnalysis model; AnalysisResult r; bool seen=false,forecast=false;
    for(uint32_t t=0;t<=430000;t+=1000) {
        float seconds=t/1000.f;
        float out=seconds<=120?50+seconds/12:seconds<=320?60-(seconds-120)*.105f:39+(seconds-320)*.01f;
        float in=seconds<=120?25:25+(seconds-120)*.035f;
        r=sample(model,cfg,t,out,in);
        if(!strcmp(r.thermal,"redistributing")) {
            seen=true; CHECK(std::isnan(r.relative_pct) && std::isnan(r.refill_eta_min));
            CHECK(!strcmp(r.model,"settling"));
        }
        if(std::isfinite(r.mixing_minimum)) {
            forecast=true; CHECK(std::fabs(r.mixing_minimum-38.65f)<.01f);
            CHECK(r.mixing_eta_min>0 && r.mixing_eta_min<200.f/60);
        }
        if(t>=320000) CHECK(std::isnan(r.mixing_minimum));
    }
    CHECK(seen && forecast);
    // The raw rate can recover immediately; the user-facing direction waits.
    for(uint32_t t=431000;t<=800000;t+=1000)
        r=sample(model,cfg,t,40.1f+(t-430000)/100000.f,35.85f+(t-430000)/100000.f);
    CHECK(!strcmp(r.thermal,"warming"));
    ThermalAnalysis contradicted;
    for(uint32_t t=0;t<=180000;t+=1000) {
        float seconds=t/1000.f;
        r=sample(contradicted,cfg,t,seconds<=120?50+seconds/12:60-(seconds-120)*.105f,
                 seconds<=120?25:25+(seconds-120)*.035f);
    }
    CHECK(std::isfinite(r.mixing_minimum));
    r=sample(contradicted,cfg,181000,35,30); CHECK(std::isnan(r.mixing_minimum));
    r=sample(contradicted,cfg,182000,50,30);
    CHECK(!strcmp(r.thermal,"redistributing") && std::isnan(r.mixing_minimum));
    r=sample(contradicted,cfg,183000,50,30,false); CHECK(!strcmp(r.quality,"invalid_data"));
    r=sample(contradicted,cfg,184000,50,30);
    CHECK(!strcmp(r.quality,"warming_up") && std::isnan(r.mixing_minimum));
    // Loss of a probe and a configuration change must discard the peak/forecast.
    r=sample(model,cfg,801000,45,35,false); CHECK(std::isnan(r.mixing_minimum));
    r=sample(model,cfg,802000,45,35); CHECK(!strcmp(r.quality,"warming_up"));
    ++cfg.revision; r=sample(model,cfg,803000,45,35); CHECK(!strcmp(r.quality,"warming_up"));
    // Other pump stages still identify the signature but have no fitted forecast.
    cfg.pump_stage=3; ++cfg.revision; ThermalAnalysis other;
    bool otherSeen=false;
    for(uint32_t t=0;t<=240000;t+=1000) {
        float seconds=t/1000.f;
        r=sample(other,cfg,t,seconds<=120?50+seconds/12:60-(seconds-120)*.105f,
                 seconds<=120?25:25+(seconds-120)*.035f);
        if(!strcmp(r.thermal,"redistributing")) otherSeen=true;
        CHECK(std::isnan(r.mixing_minimum));
    }
    CHECK(otherSeen);
    // Ordinary cooling of both pipes is not the opposing-temperature signature.
    ThermalAnalysis cooling; cfg.heat_model_enabled=0; cfg.flow_model_enabled=0; ++cfg.revision;
    for(uint32_t t=0;t<=300000;t+=1000) {
        r=sample(cooling,cfg,t,60-t/60000.f,40-t/60000.f);
        CHECK(strcmp(r.thermal,"redistributing") && std::isnan(r.mixing_minimum));
    }
    // Slow but continuing changes retain direction; genuinely flat water exits it.
    ThermalAnalysis hysteresis; cfg=AnalysisConfig{}; cfg.smooth_s=1; cfg.trend_s=30;
    uint32_t now=0; float out=60;
    const float rates[]={.2f,.1f,.02f,-.2f,-.1f,-.02f};
    const char *expected[]={"warming","warming","steady","cooling","cooling","steady"};
    for(unsigned phase=0;phase<6;++phase) {
        for(unsigned sec=0;sec<420;++sec) { out+=rates[phase]/60; r=sample(hysteresis,cfg,now,out,40); now+=1000; }
        CHECK(!strcmp(r.thermal,expected[phase]));
    }
    // A high inlet keeps warning priority even during a sharp redistribution.
    r=sample(hysteresis,cfg,now,55,90); CHECK(!strcmp(r.advice,"check_heat_removal"));
}
static void confirmed_trend_tests() {
    AnalysisConfig cfg; cfg.smooth_s=10; cfg.trend_s=60;
    ThermalAnalysis model; AnalysisResult r;
    // DS18B20-sized oscillations around a stationary temperature cannot alternate labels.
    for(uint32_t t=0;t<=900000;t+=1000) {
        float wave=.12f*std::sin(t/10000.f);
        r=sample(model,cfg,t,50+wave,40);
        if(t<240000) CHECK(!strcmp(r.thermal,"unknown"));
        else CHECK(!strcmp(r.thermal,"steady"));
    }
    // Established increase survives a 20 s reversal, then follows sustained cooling.
    float out=50; uint32_t now=901000;
    for(unsigned sec=0;sec<600;++sec,now+=1000) { out+=.3f/60; r=sample(model,cfg,now,out,40); }
    CHECK(!strcmp(r.thermal,"warming"));
    for(unsigned sec=0;sec<20;++sec,now+=1000) {
        out-=.5f/60; r=sample(model,cfg,now,out,40); CHECK(!strcmp(r.thermal,"warming"));
    }
    for(unsigned sec=0;sec<300;++sec,now+=1000) {
        out+=.3f/60; r=sample(model,cfg,now,out,40); CHECK(!strcmp(r.thermal,"warming"));
    }
    const uint32_t reverseAt=now; uint32_t changedAt=0;
    for(unsigned sec=0;sec<600;++sec,now+=1000) {
        out-=.5f/60; r=sample(model,cfg,now,out,40);
        if(!strcmp(r.thermal,"cooling") && !changedAt) changedAt=now;
        if(sec<60) CHECK(strcmp(r.thermal,"cooling"));
    }
    CHECK(changedAt && age(changedAt,reverseAt)>=60000 && age(changedAt,reverseAt)<360000);
    CHECK(!strcmp(r.thermal,"cooling"));
    // Sensor loss immediately clears the trend; no retained direction after recovery.
    r=sample(model,cfg,now,out,40,false); CHECK(!strcmp(r.thermal,"unknown") && !strcmp(r.quality,"invalid_data"));
    r=sample(model,cfg,now+1000,out,40); CHECK(!strcmp(r.thermal,"unknown"));
    // Alerts are not delayed by the longer label window or its confirmation.
    r=sample(model,cfg,now+2000,90,40); CHECK(!strcmp(r.advice,"check_heat_removal"));
    ThermalAnalysis rapid;
    for(uint32_t t=0;t<=90000;t+=1000) r=sample(rapid,cfg,t,40+t/15000.f,30);
    CHECK(!strcmp(r.advice,"check_rising_temperature") && !strcmp(r.thermal,"unknown"));
    // millis wrap must not defeat the confirmation timer.
    ThermalAnalysis wrapped; const uint32_t origin=UINT32_MAX-210000;
    for(uint32_t t=0;t<=600000;t+=1000) r=sample(wrapped,cfg,origin+t,40+t/120000.f,30);
    CHECK(!strcmp(r.thermal,"warming") && r.thermal_rate>.4f);
}
static void analysis_storage_tests() {
    // Exact v1 layout: header, 124-byte config prefix, CRC. No startup rewrite.
    unsigned char legacy[136]{}; uint32_t magic=0x414e4c31,format=1,checksum;
    AnalysisConfig original; original.revision=19; original.ambient_c=23.4f; original.smooth_s=10; original.trend_s=60;
    std::memcpy(legacy,&magic,4); std::memcpy(legacy+4,&format,4); std::memcpy(legacy+8,&original,124);
    checksum=crc32(legacy,132); std::memcpy(legacy+132,&checksum,4);
    AnalysisConfig decoded; CHECK(decode_analysis(legacy,sizeof(legacy),decoded));
    CHECK(!memcmp(&decoded,&original,124) && decoded.thermal_trend_s==180 && decoded.thermal_hold_s==60);
    for(size_t i=0;i<sizeof(legacy);++i) {
        legacy[i]^=1; auto unchanged=decoded;
        CHECK(!decode_analysis(legacy,sizeof(legacy),decoded)); CHECK(!memcmp(&decoded,&unchanged,sizeof(decoded))); legacy[i]^=1;
    }
    CHECK(!decode_analysis(nullptr,0,decoded)); CHECK(!decode_analysis(legacy,sizeof(legacy)-1,decoded));
    decoded.thermal_trend_s=240; decoded.thermal_hold_s=90;
    AnalysisStored current; current.config=decoded; seal(current); AnalysisConfig roundtrip;
    CHECK(decode_analysis(&current,sizeof(current),roundtrip) && !memcmp(&decoded,&roundtrip,sizeof(decoded)));
    current.format=4; seal(current); CHECK(!decode_analysis(&current,sizeof(current),roundtrip));
    unsigned char v2[144]{}; format=2;
    std::memcpy(v2,&magic,4); std::memcpy(v2+4,&format,4); std::memcpy(v2+8,&decoded,132);
    checksum=crc32(v2,140); std::memcpy(v2+140,&checksum,4);
    CHECK(decode_analysis(v2,sizeof(v2),roundtrip));
    CHECK(!memcmp(&roundtrip,&decoded,132) && roundtrip.refuel_enabled==0 && roundtrip.refuel_urgent_c==33);
    for(size_t i=0;i<sizeof(v2);++i) {
        v2[i]^=1; CHECK(!decode_analysis(v2,sizeof(v2),roundtrip)); v2[i]^=1;
    }
}
static void refuel_tests() {
    AnalysisConfig c; c.smooth_s=10; c.trend_s=60; c.refuel_enabled=1;
    ThermalAnalysis m; AnalysisResult r; uint32_t t=0;
    // Cold water / first warm-up cannot masquerade as spent fuel.
    for(;t<=1800000;t+=1000) {
        r=sample(m,c,t,32,30); CHECK(r.refuel!=RefuelState::Refuel && r.refuel!=RefuelState::LastChance);
    }
    // Observe a complete established heating period, then the annotated kind of cooling.
    for(unsigned i=0;i<1200;++i,t+=1000) r=sample(m,c,t,52.2f+.1f*std::sin(i/30.f),46.5f);
    CHECK(r.refuel_cycle_seen && r.refuel==RefuelState::None);
    bool ordinary=false,urgent=false; float out=52.2f,in=46.5f;
    for(unsigned i=0;i<7200;++i,t+=1000) {
        out=52.2f-20.2f*i/7200; in=46.5f-16.2f*i/7200;
        r=sample(m,c,t,out,in);
        ordinary|=r.refuel==RefuelState::Refuel; urgent|=r.refuel==RefuelState::LastChance;
        if(r.refuel==RefuelState::LastChance) CHECK(ordinary);
    }
    CHECK(ordinary && urgent && r.refuel==RefuelState::LastChance);
    // No blinking on threshold noise, and a bad probe immediately removes the claim.
    for(unsigned i=0;i<30;++i,t+=1000) { r=sample(m,c,t,out+.1f*std::sin(float(i)),in); CHECK(r.refuel==RefuelState::LastChance); }
    for(unsigned i=0;i<3;++i,t+=1000) { r=sample(m,c,t,out,in,false); CHECK(r.refuel==RefuelState::Unknown); }
    for(unsigned i=0;i<119;++i,t+=1000) { r=sample(m,c,t,out,in); CHECK(r.refuel==RefuelState::Unknown); }
    for(unsigned i=0;i<5;++i,t+=1000) r=sample(m,c,t,out,in);
    CHECK(r.refuel==RefuelState::LastChance);
    // Sustained renewed heat clears the advisory; it does not assert actual refuelling.
    for(unsigned i=0;i<600;++i,t+=1000) r=sample(m,c,t,out+i/60.f,in);
    CHECK(r.refuel==RefuelState::None);
    // A long gap or changed configuration must lose the old combustion-cycle context.
    t+=31000; r=sample(m,c,t,32,30); CHECK(r.refuel==RefuelState::Unknown && !r.refuel_cycle_seen);
    ++c.revision; r=sample(m,c,t+1000,32,30); CHECK(!r.refuel_cycle_seen);
    c.refuel_enabled=0; r=sample(m,c,t+2000,32,30); CHECK(r.refuel==RefuelState::Disabled);
    auto bad=c; bad.refuel_urgent_c=bad.refuel_ready_c; CHECK(!valid(bad));
    bad=c; bad.refuel_history_s=bad.refuel_smooth_s-1; CHECK(!valid(bad));
    // A pump-start pattern (outlet down, inlet up) is not dwindling combustion.
    c.refuel_enabled=1; ThermalAnalysis pump;
    for(t=0;t<1800000;t+=1000) r=sample(pump,c,t,55,30);
    for(unsigned i=0;i<600;++i,t+=1000) {
        r=sample(pump,c,t,55-i*.035f,30+i*.005f);
        CHECK(r.refuel!=RefuelState::Refuel && r.refuel!=RefuelState::LastChance);
    }
    // A restart at already-low temperatures never invents a previous hot cycle.
    ThermalAnalysis low;
    for(t=0;t<1800000;t+=1000) { r=sample(low,c,UINT32_MAX-200000+t,34-t/900000.f,32-t/900000.f); CHECK(!r.refuel_cycle_seen); }
    CHECK(r.refuel==RefuelState::None);
}
int main() {
    refuel_tests();
    analysis_storage_tests();
    confirmed_trend_tests();
    stove_phase_tests();
    transition_tests();
    AnalysisConfig cfg; CHECK(valid(cfg)); AnalysisStored stored; seal(stored); CHECK(valid(stored));
    for(size_t i=0;i<sizeof(stored);++i) { auto bad=stored; reinterpret_cast<unsigned char *>(&bad)[i]^=1; CHECK(!valid(bad)); }
    auto bad=cfg; bad.ambient_c=std::numeric_limits<float>::infinity(); CHECK(!valid(bad));
    bad=cfg; bad.enabled=0.5f; CHECK(!valid(bad)); bad=cfg; bad.max_gap_s=bad.trend_s; CHECK(!valid(bad));
    bad=cfg; bad.heat_model_enabled=1; CHECK(!valid(bad));
    ThermalAnalysis model; auto r=run(model,cfg);
    CHECK(!strcmp(r.quality,"ready") && !strcmp(r.thermal,"steady"));
    CHECK(std::fabs(r.outlet_rate)<0.0001 && std::isnan(r.relative_pct) && std::isnan(r.flow_score));
    CHECK(std::isnan(r.refill_eta_min) && r.circulation==Circulation::Unknown);
    r=sample(model,cfg,401000,60,40,false); CHECK(!strcmp(r.quality,"invalid_data") && std::isnan(r.outlet_rate));
    r=sample(model,cfg,402000); CHECK(!strcmp(r.quality,"warming_up"));
    cfg.flow_model_enabled=1; cfg.flow_bias=-10; cfg.hold_s=0; cfg.settle_s=0;
    cfg.heat_model_enabled=1; cfg.loss_per_min=0.01f; cfg.reference_rate=1; cfg.capacity_kj_k=120; ++cfg.revision;
    CHECK(valid(cfg)); r=run(model,cfg);
    CHECK(r.circulation==Circulation::Stagnant && std::fabs(r.relative_pct-35)<0.001 && std::fabs(r.source_kw-0.7)<0.001);
    cfg.flow_bias=10; cfg.flow_l_min=5; cfg.flow_per_min=cfg.water_kj_l_k*cfg.flow_l_min/cfg.capacity_kj_k; ++cfg.revision;
    r=run(model,cfg); CHECK(r.circulation==Circulation::Flow && r.reference_exceeded);
    CHECK(std::fabs(r.export_kw-6.966667)<0.001 && std::fabs(r.source_kw-7.666667)<0.001);
    CHECK(std::isnan(sample(model,cfg,500000).relative_pct)); // gap invalidates learned history
    cfg.flow_bias=0; ++cfg.revision; r=run(model,cfg);
    CHECK(r.circulation==Circulation::Unknown && std::isnan(r.relative_pct));
    cfg.flow_bias=-10; cfg.loss_per_min=0.05f; cfg.reference_rate=3; ++cfg.revision;
    for(uint32_t t=0;t<=500000;t+=1000) { float seconds=t/1000.f; r=sample(model,cfg,t,60+0.01f*seconds-0.00002f*seconds*seconds); }
    CHECK(!strcmp(r.power_trend,"falling") && std::isfinite(r.refill_eta_min) && r.refill_eta_min>=0);
    r=sample(model,cfg,501000,90); CHECK(!strcmp(r.advice,"check_heat_removal"));
    cfg.ambient_c=26; ++cfg.revision; r=sample(model,cfg,502000); CHECK(!strcmp(r.quality,"warming_up"));
    ThermalAnalysis wrapping; cfg=AnalysisConfig{};
    for(uint32_t t=0;t<=120000;t+=1000) r=sample(wrapping,cfg,UINT32_MAX-2000+t);
    CHECK(!strcmp(r.quality,"ready") && std::fabs(r.outlet_rate)<0.0001);
    std::puts("PASS: analysis CRC/ranges, unknown defaults, slopes, stale/gaps, inferred modes, heat balance/units, unclipped reference, forecast, warning priority, reset and timer wrap");
}
