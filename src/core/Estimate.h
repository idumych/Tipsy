// Tipsy: the estimate itself, with no BeAPI headers so it can be tested anywhere.
//
// The formula, the effects table and the rule that a session ends when the
// estimate reaches zero come from SoberUp, a Pebble watch app by
// AlumniLikeTurtles (MIT licence, https://github.com/kevincon/SoberUp).
//
// Copyright 2026 the Tipsy contributors. MIT licence.
#ifndef TIPSY_ESTIMATE_H
#define TIPSY_ESTIMATE_H

#include <cstdint>
#include <string>

namespace tipsy {

enum Sex {
	kFemale = 0,
	kMale = 1
};

enum WeightUnit {
	kKilograms = 0,
	kPounds = 1
};

static const int kMaxDrinks = 99;
static const int kEffectsPerTier = 3;
static const int kSecondsPerEffect = 4;

struct Profile {
	double	weightKg = 70.0;
	Sex		sex = kFemale;
};

// A drinking session: how many standard drinks, and when the first one was had.
struct Session {
	int32_t	drinks = 0;
	int64_t	startTime = 0;	// seconds since the epoch; 0 when no session runs
};

struct Reading {
	double	bac = 0.0;			// percent (grams of alcohol per 100 ml of blood)
	double	hoursToZero = 0.0;
	int		tier = 0;			// row of the effects table
};

double BodyWater(Sex sex);
double Metabolism(Sex sex);			// percent per hour

// Widmark-style estimate (the "EBAC" formula): one standard drink is 10 g of
// alcohol. Clamped to [0, 1].
double EstimateBac(int32_t drinks, double hours, const Profile& profile);
double HoursToZero(double bac, const Profile& profile);

int EffectTier(double bac);
// The effect to show for a tier; index wraps around the tier's three effects.
// Empty for tier 0 (no noticeable effects).
const char* EffectText(int tier, int index);
// Which of the tier's effects to show, given the seconds since the session began.
int EffectIndex(int64_t secondsElapsed);

Session AddDrink(Session session, int64_t now);
Session RemoveDrink(Session session);

// The estimate at `now`. A session whose estimate has reached zero is over:
// `session` is reset (as SoberUp does), and `ended` tells the caller to save it.
Reading Evaluate(Session& session, const Profile& profile, int64_t now,
	bool* ended = nullptr);

double PoundsToKilograms(double pounds);
double KilogramsToPounds(double kilograms);

// "0.084%"
std::string FormatBac(double bac);
// "4 h 56 min", "45 min", "0 min"
std::string FormatDuration(double hours);

}	// namespace tipsy

#endif	// TIPSY_ESTIMATE_H
