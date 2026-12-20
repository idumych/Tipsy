// Copyright 2026 the Tipsy contributors. MIT licence.
#include "State.h"

#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>

#include <sys/stat.h>

#include "Constants.h"


static status_t
SettingsPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path, true);
	if (status != B_OK)
		return status;
	return path.Append(kSettingsFileName);
}


bool
LoadState(TipsyState& state)
{
	BPath path;
	if (SettingsPath(path) != B_OK)
		return false;

	BFile file(path.Path(), B_READ_ONLY);
	BMessage archive;
	if (file.InitCheck() != B_OK || archive.Unflatten(&file) != B_OK)
		return false;

	TipsyState loaded;

	double weight;
	if (archive.FindDouble("weight_kg", &weight) == B_OK && weight > 0)
		loaded.profile.weightKg = weight;
	int32 value;
	if (archive.FindInt32("sex", &value) == B_OK)
		loaded.profile.sex = value == tipsy::kMale ? tipsy::kMale : tipsy::kFemale;
	if (archive.FindInt32("unit", &value) == B_OK)
		loaded.unit = value == tipsy::kPounds ? tipsy::kPounds : tipsy::kKilograms;
	if (archive.FindInt32("drinks", &value) == B_OK && value > 0
		&& value <= tipsy::kMaxDrinks) {
		int64 start;
		if (archive.FindInt64("start_time", &start) == B_OK) {
			loaded.session.drinks = value;
			loaded.session.startTime = start;
		}
	}
	archive.FindBool("accepted_terms", &loaded.acceptedTerms);
	archive.FindBool("profile_set", &loaded.profileSet);
	archive.FindRect("main_frame", &loaded.mainFrame);
	archive.FindRect("settings_frame", &loaded.settingsFrame);

	state = loaded;
	return true;
}


status_t
SaveState(const TipsyState& state)
{
	BPath path;
	status_t status = SettingsPath(path);
	if (status != B_OK)
		return status;

	BMessage archive('Tsta');
	archive.AddDouble("weight_kg", state.profile.weightKg);
	archive.AddInt32("sex", state.profile.sex);
	archive.AddInt32("unit", state.unit);
	archive.AddInt32("drinks", state.session.drinks);
	archive.AddInt64("start_time", state.session.startTime);
	archive.AddBool("accepted_terms", state.acceptedTerms);
	archive.AddBool("profile_set", state.profileSet);
	if (state.mainFrame.IsValid())
		archive.AddRect("main_frame", state.mainFrame);
	if (state.settingsFrame.IsValid())
		archive.AddRect("settings_frame", state.settingsFrame);

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = file.InitCheck();
	if (status != B_OK)
		return status;
	return archive.Flatten(&file);
}


int64
StateFileStamp()
{
	BPath path;
	if (SettingsPath(path) != B_OK)
		return 0;

	struct stat info;
	if (stat(path.Path(), &info) != 0)
		return 0;

	return (int64)info.st_mtim.tv_sec * 1000000000LL + info.st_mtim.tv_nsec
		+ (int64)info.st_size * 7919;
}
