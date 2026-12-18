#pragma once

#include <stddef.h>
#include <stdint.h>

struct EfficiencyCurvePoint {
  float loadPercent;
  float efficiencyPercent;
};

struct EfficiencyCurve {
  const EfficiencyCurvePoint *points;
  uint8_t pointCount;
};

struct EfficiencyProfile {
  const char *id;
  const char *label;
  const char *source;
  EfficiencyCurve curves[3];
};

template <size_t N>
static constexpr uint8_t efficiencyPointCount(const EfficiencyCurvePoint (&)[N]) {
  return static_cast<uint8_t>(N);
}

// Measured at the load terminals at 120 VAC on 2026-07-25. Source:
// firmware/efficiency-results/efficiency_loss_20260725T195731Z.csv
//
// Load output uses the STM32 terminal-voltage measurements: V * I for the
// Chroma and V^2 / R for each enabled resistor group, with R = 12 V / 24.9 A.
// Load percentage uses the simultaneous PMBus system-output reading divided
// by 900 W per active PSU because that is the load signal available to the
// firmware at runtime. Efficiency uses STM32-derived terminal output divided
// by total AC input from all three smart plugs, including standby draw from
// inactive supplies.
static const EfficiencyCurvePoint kMeasuredVoltage120V1PsuEfficiencyCurve[] = {
    {0.0f, 0.0f},
    {6.527777f, 69.164355f},
    {10.388889f, 79.428339f},
    {20.763889f, 87.342720f},
    {29.819444f, 88.960221f},
    {40.111111f, 90.414150f},
    {50.472223f, 90.889559f},
    {58.333333f, 90.354894f},
    {69.111111f, 91.599237f},
    {79.513889f, 90.593334f},
    {88.375000f, 89.847538f},
    {99.555556f, 88.914793f},
};

static const EfficiencyCurvePoint kMeasuredVoltage120V2PsuEfficiencyCurve[] = {
    {0.0f, 0.0f},
    {5.992424f, 73.338960f},
    {10.666667f, 83.055952f},
    {20.470899f, 89.293360f},
    {29.600000f, 90.337094f},
    {39.200000f, 92.127646f},
    {47.991228f, 93.178007f},
    {58.370370f, 92.782911f},
    {68.351852f, 92.806152f},
    {78.404762f, 92.295753f},
    {89.122223f, 91.021659f},
    {97.510417f, 91.023169f},
};

static const EfficiencyCurvePoint kMeasuredVoltage120V3PsuEfficiencyCurve[] = {
    {0.0f, 0.0f},
    {5.976852f, 77.578390f},
    {10.733333f, 85.821901f},
    {19.900673f, 89.736538f},
    {29.469136f, 92.097657f},
    {38.920988f, 93.516256f},
    {47.935802f, 94.569185f},
    {57.348148f, 94.462219f},
    {66.551657f, 94.124269f},
    {75.748148f, 93.643677f},
    {81.333333f, 92.876363f},
};

static const EfficiencyProfile kEfficiencyProfile = {
    "measured-voltage-120v-20260725",
    "Measured load-terminal voltage at 120 V on 2026-07-25",
    "efficiency-results/efficiency_loss_20260725T195731Z.csv",
    {
        {kMeasuredVoltage120V1PsuEfficiencyCurve, efficiencyPointCount(kMeasuredVoltage120V1PsuEfficiencyCurve)},
        {kMeasuredVoltage120V2PsuEfficiencyCurve, efficiencyPointCount(kMeasuredVoltage120V2PsuEfficiencyCurve)},
        {kMeasuredVoltage120V3PsuEfficiencyCurve, efficiencyPointCount(kMeasuredVoltage120V3PsuEfficiencyCurve)},
    },
};
