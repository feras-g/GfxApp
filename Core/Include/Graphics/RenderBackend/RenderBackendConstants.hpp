#pragma once

#include <numeric>

/*
 *	 Pipeling frames allows the GPU and CPU to still have work to perform
 *   when either one finishes early, avoiding idle times. Recommanded number of frames in flight is 2.
 *   This number is NOT linked to the number of swapchain images.
 */
static constexpr uint32_t NUM_FRAMES_IN_FLIGHT = 2;