/**
 * @file Doctor.h
 * @brief Doctor record: key fields, CSV parsing and shift-time helpers.
 */
#pragma once
#include <iosfwd>
#include <string>
#include <vector>
#include "Patient.h"

/**
 * @brief One patient visit in a doctor's schedule.
 *
 * Hospital keeps a list of these per doctor (Hospital::lookupSchedule);
 * the doctor is the key of that list, so it isn't stored here.
 */
struct Appointment {
   Patient apptPatient;  ///< Patient who was seen, as they were when the visit started.
   int startAppt;        ///< Clock time the visit started, in minutes since midnight of day one.
   int endAppt;          ///< Clock time the visit ends, in minutes since midnight of day one.
};

/**
 * @brief One doctor, as read from a CSV line such as
 *        "Whitney Hill,44,1982-04-30,Otolaryngology,10:00 PM,8:00 AM".
 *
 * The key is (name, age, dob); skill and shift times are data, not key.
 */
struct Doctor {
    std::string name;         ///< Full name, e.g. "Whitney Hill". Part of the key.
    int age = 0;              ///< Age in years. Part of the key.
    std::string dob;          ///< Date of birth, YYYY-MM-DD. Part of the key.
    std::string skill;        ///< Medical specialty, e.g. "Cardiology".
    std::string shiftStart;   ///< Shift start as written in the file, e.g. "10:00 PM".
    std::string shiftEnd;     ///< Shift end as written in the file; may be earlier than the start (overnight).
    int skillLevel = 3;       ///< 1 (junior) to 5 (expert); optional 7th CSV column, 3 if missing.

    /// @brief Creates an empty doctor (used as a key or before fromCsv fills it in).
    Doctor() = default;

    /**
     * @brief How long this doctor takes to see one patient.
     * @return Minutes per visit: 50 at skill 1 down to 10 at skill 5.
     */
    int visitMinutes() const { return 60 - 10 * skillLevel; }

    /**
     * @brief Orders doctors by key: name, then age, then date of birth.
     * @param o Doctor to compare against.
     * @return true if this doctor's key comes before o's.
     */
    bool operator<(const Doctor& o) const;

    /**
     * @brief Compares doctors by key (name, age, dob) only.
     * @param o Doctor to compare against.
     * @return true if both have the same name, age and date of birth.
     */
    bool operator==(const Doctor& o) const;

    /**
     * @brief Parses one CSV line into a Doctor.
     * @param line A line with six or seven comma-separated fields:
     *             name, age, dob, skill, shift start, shift end[, skill level 1-5].
     * @param out Receives the parsed doctor; left unchanged if parsing fails.
     * @return true on success; false if the line is malformed.
     */
    static bool fromCsv(const std::string& line, Doctor& out);

    /**
     * @brief Converts a 12-hour time to minutes since midnight.
     * @param time12 Time such as "10:00 PM", "10:00PM" or "8:30 am".
     * @return Minutes since midnight (0-1439), or -1 if the text is not a valid time.
     */
    static int toMinutes(const std::string& time12);

    /**
     * @brief Whether the doctor is working at a given time of day.
     *
     * The start time is included and the end time is not. Overnight shifts
     * (end earlier than start) wrap past midnight. A shift whose start equals
     * its end counts as 24 hours.
     *
     * @param minutesSinceMidnight Time to check, 0-1439 (see toMinutes).
     * @return true if the time falls within the shift.
     */
    bool onShift(int minutesSinceMidnight) const;
};

/**
 * @brief Prints a doctor as "Name (age, dob) Skill start - end".
 * @param os Stream to write to.
 * @param d Doctor to print.
 * @return The same stream, for chaining.
 */
std::ostream& operator<<(std::ostream& os, const Doctor& d);
