#pragma once

struct Cpu;

namespace cheats {

bool enabled();
void set_enabled(bool on);
bool infinite_lives();
void set_infinite_lives(bool on);
void add_lives(int count);
void add_coins(int count);
bool infinite_time();
void set_infinite_time(bool on);
void set_time_seconds(int seconds);
void add_time_seconds(int seconds);
bool rapid_fire();
void set_rapid_fire(bool on);
bool super_star();
void set_super_star(bool on);
bool noclip();
void set_noclip(bool on);
void request_power(int mode);
void spawn_yoshi();
int pending_power();
int power();
void before_logic(Cpu* cpu);
void after_logic(Cpu* cpu);

}
