// Tipsy: the estimate itself. See Estimate.h for where it comes from.
//
// Copyright 2026 the Tipsy contributors. MIT licence.
#include "Estimate.h"

#include <cmath>
#include <cstdio>

namespace tipsy {

namespace {

// From SoberUp's alcohol_effects.h. "Call 911" became "Call for help", and the
// last row's "..." an ellipsis.
const char* const kEffects[][kEffectsPerTier] = {
	{"", "", ""},
	{"Mild euphoria", "Relaxation", "Joyousness"},
	{"Blunted feelings", "Disinhibition", "Extroversion"},
	{"Over-expression", "Anger or sadness", "Decreased libido"},
	{"Stupor", "Motor impairment", "Memory blackout"},
	{"Unconsciousness", "Possible death", "CNS depression"},
	{"Lack of behavior", "Unconsciousness", "Possible death"},
	{"Poisoning", "Death", "Call for help"},
	{"\xE2\x80\xA6", "\xE2\x80\xA6", "\xE2\x80\xA6"}
};

const int kTierCount = sizeof(kEffects) / sizeof(kEffects[0]);

const double kPoundsPerKilogram = 2.20462262;

}	// namespace


double
BodyWater(Sex sex)
{
	return sex == kMale ? 0.58 : 0.49;
}


double
Metabolism(Sex sex)
{
	return sex == kMale ? 0.015 : 0.017;
}


double
EstimateBac(int32_t drinks, double hours, const Profile& profile)
{
	if (drinks <= 0 || profile.weightKg <= 0)
		return 0.0;

	double bac = (0.806 * drinks * 1.2) / (BodyWater(profile.sex) * profile.weightKg)
		- Metabolism(profile.sex) * hours;
	if (bac <= 0.0)
		return 0.0;
	if (bac > 1.0)
		return 1.0;
	return bac;
}


double
HoursToZero(double bac, const Profile& profile)
{
	if (bac <= 0.0)
		return 0.0;
	return bac / Metabolism(profile.sex);
}


int
EffectTier(double bac)
{
	if (bac < 0.03) return 0;
	if (bac < 0.06) return 1;
	if (bac < 0.09) return 2;
	if (bac < 0.2) return 3;
	if (bac < 0.3) return 4;
	if (bac < 0.4) return 5;
	if (bac < 0.5) return 6;
	if (bac < 0.75) return 7;
	return 8;
}


const char*
EffectText(int tier, int index)
{
	if (tier < 0 || tier >= kTierCount)
		return "";
	if (index < 0)
		index = 0;
	return kEffects[tier][index % kEffectsPerTier];
}


int
EffectIndex(int64_t secondsElapsed)
{
	if (secondsElapsed < 0)
		secondsElapsed = 0;
	return (int)((secondsElapsed / kSecondsPerEffect) % kEffectsPerTier);
}


Session
AddDrink(Session session, int64_t now)
{
	if (session.drinks <= 0) {
		session.drinks = 0;
		session.startTime = now;
	}
	if (session.drinks < kMaxDrinks)
		session.drinks++;
	return session;
}


Session
RemoveDrink(Session session)
{
	if (session.drinks > 1) {
		session.drinks--;
		return session;
	}
	return Session();
}


Reading
Evaluate(Session& session, const Profile& profile, int64_t now, bool* ended)
{
	if (ended != nullptr)
		*ended = false;

	Reading reading;
	if (session.drinks <= 0)
		return reading;

	int64_t elapsed = now - session.startTime;
	if (elapsed < 0)
		elapsed = 0;

	reading.bac = EstimateBac(session.drinks, elapsed / 3600.0, profile);
	if (reading.bac <= 0.0) {
		session = Session();
		if (ended != nullptr)
			*ended = true;
		return Reading();
	}

	reading.hoursToZero = HoursToZero(reading.bac, profile);
	reading.tier = EffectTier(reading.bac);
	return reading;
}


double
PoundsToKilograms(double pounds)
{
	return pounds / kPoundsPerKilogram;
}


double
KilogramsToPounds(double kilograms)
{
	return kilograms * kPoundsPerKilogram;
}


std::string
FormatBac(double bac)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%.3f%%", bac < 0 ? 0.0 : bac);
	return buffer;
}


std::string
FormatDuration(double hours)
{
	if (hours < 0)
		hours = 0;
	// Round up to the next minute, so the countdown never says 0 min while
	// some alcohol is left
	long minutes = (long)std::ceil(hours * 60.0 - 1e-9);
	char buffer[32];
	if (minutes >= 60)
		snprintf(buffer, sizeof(buffer), "%ld h %ld min", minutes / 60, minutes % 60);
	else
		snprintf(buffer, sizeof(buffer), "%ld min", minutes);
	return buffer;
}

}	// namespace tipsy
