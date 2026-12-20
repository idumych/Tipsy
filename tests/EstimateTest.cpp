// Host-side tests for the portable core (no BeAPI needed).
#include "Estimate.h"

#include <cmath>
#include <cstdio>
#include <cstring>

using namespace tipsy;

static int sFailures = 0;

#define CHECK(condition) \
	do { \
		if (!(condition)) { \
			fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition); \
			sFailures++; \
		} \
	} while (0)

static bool
Near(double a, double b, double epsilon = 1e-4)
{
	return std::fabs(a - b) < epsilon;
}


static void
TestEstimate()
{
	Profile male;
	male.weightKg = 72.0;
	male.sex = kMale;

	// 4 drinks after half an hour: 0.806*4*1.2 / (0.58*72) - 0.015*0.5
	CHECK(Near(EstimateBac(4, 0.5, male), 3.8688 / 41.76 - 0.0075));

	Profile female;
	female.weightKg = 72.0;
	female.sex = kFemale;
	// Same drinks give a higher estimate for the smaller body water fraction
	CHECK(EstimateBac(4, 0.5, female) > EstimateBac(4, 0.5, male));
	CHECK(Near(EstimateBac(4, 0.5, female), 3.8688 / (0.49 * 72) - 0.017 * 0.5));

	CHECK(EstimateBac(0, 0, male) == 0.0);
	CHECK(EstimateBac(1, 100, male) == 0.0);		// long gone
	CHECK(EstimateBac(99, 0, female) == 1.0);		// clamped

	Profile nobody;
	nobody.weightKg = 0;
	CHECK(EstimateBac(3, 0, nobody) == 0.0);

	CHECK(Near(HoursToZero(0.09, male), 6.0));
	CHECK(HoursToZero(0, male) == 0.0);
}


static void
TestEffects()
{
	CHECK(EffectTier(0.0) == 0);
	CHECK(EffectTier(0.0299) == 0);
	CHECK(EffectTier(0.03) == 1);
	CHECK(EffectTier(0.08) == 2);
	CHECK(EffectTier(0.1) == 3);
	CHECK(EffectTier(0.25) == 4);
	CHECK(EffectTier(0.35) == 5);
	CHECK(EffectTier(0.45) == 6);
	CHECK(EffectTier(0.6) == 7);
	CHECK(EffectTier(0.9) == 8);

	CHECK(strcmp(EffectText(0, 0), "") == 0);
	CHECK(strcmp(EffectText(2, 1), "Disinhibition") == 0);
	CHECK(strcmp(EffectText(2, 4), "Disinhibition") == 0);	// wraps
	CHECK(strcmp(EffectText(42, 0), "") == 0);

	CHECK(EffectIndex(0) == 0);
	CHECK(EffectIndex(3) == 0);
	CHECK(EffectIndex(4) == 1);
	CHECK(EffectIndex(8) == 2);
	CHECK(EffectIndex(12) == 0);
	CHECK(EffectIndex(-5) == 0);
}


static void
TestSession()
{
	Session session;
	session = AddDrink(session, 1000);
	CHECK(session.drinks == 1 && session.startTime == 1000);
	session = AddDrink(session, 2000);
	CHECK(session.drinks == 2 && session.startTime == 1000);	// start stays

	session = RemoveDrink(session);
	CHECK(session.drinks == 1 && session.startTime == 1000);
	session = RemoveDrink(session);
	CHECK(session.drinks == 0 && session.startTime == 0);
	session = RemoveDrink(session);
	CHECK(session.drinks == 0);

	for (int i = 0; i < 120; i++)
		session = AddDrink(session, 5000);
	CHECK(session.drinks == kMaxDrinks);

	Profile profile;
	profile.weightKg = 80;
	profile.sex = kMale;

	Session one = AddDrink(Session(), 0);
	bool ended = true;
	Reading reading = Evaluate(one, profile, 60, &ended);
	CHECK(!ended);
	CHECK(reading.bac > 0.0);
	CHECK(one.drinks == 1);

	// One drink is gone after a few hours: the session ends and resets
	reading = Evaluate(one, profile, 6 * 3600, &ended);
	CHECK(ended);
	CHECK(reading.bac == 0.0);
	CHECK(one.drinks == 0 && one.startTime == 0);

	// A clock that went backwards counts as no time passed
	Session future = AddDrink(Session(), 10000);
	reading = Evaluate(future, profile, 9000);
	CHECK(Near(reading.bac, EstimateBac(1, 0, profile)));
}


static void
TestFormatting()
{
	CHECK(FormatBac(0.08414) == "0.084%");
	CHECK(FormatBac(0) == "0.000%");
	CHECK(FormatBac(-1) == "0.000%");

	CHECK(FormatDuration(0) == "0 min");
	CHECK(FormatDuration(0.75) == "45 min");
	CHECK(FormatDuration(4 + 56 / 60.0) == "4 h 56 min");
	CHECK(FormatDuration(1.0) == "1 h 0 min");
	CHECK(FormatDuration(0.001) == "1 min");			// rounds up

	CHECK(Near(PoundsToKilograms(KilogramsToPounds(70)), 70));
	CHECK(Near(KilogramsToPounds(1), 2.20462262));
}


int
main()
{
	TestEstimate();
	TestEffects();
	TestSession();
	TestFormatting();

	if (sFailures != 0) {
		fprintf(stderr, "%d check(s) failed\n", sFailures);
		return 1;
	}
	printf("EstimateTest: all checks passed\n");
	return 0;
}
