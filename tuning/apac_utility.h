#ifndef APAC_UTILITY_H
#define APAC_UTILITY_H

#include "../src/header/apac_internal.h"

// Utility functions for benchmarking and tuning

uint64_t apac_cpu_timer(void);

int apac_pin_thread_to_core(uint32_t core_id);

void apac_disable_dfs(void);

void apac_restore_dfs(void); 

#endif