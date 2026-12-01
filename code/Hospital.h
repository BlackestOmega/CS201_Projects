/**
 * @file Hospital.h
 * @brief The simulation: ties the doctor and patient B-trees, the waiting-room
 *        heap and the clock together.
 */
#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "BTree.h"
#include "Doctor.h"
#include "DoctorDB.h"
#include "Patient.h"
#include "PatientQueue.h"
#include "visual.h"

/**
 * @brief One patient currently being seen by a doctor.
 */
struct Treatment {
    Patient patient;   ///< Patient being seen.
    Doctor doctor;     ///< Doctor seeing them (a copy; the B-tree keeps the record).
    int endsAt;        ///< Clock time (minutes) when the visit is over.
};

/**
 * @brief Runs Nota Hospital one time step at a time.
 *
 * Every step:
 *  1. visits that are over end and those patients go home,
 *  2. every 15 minutes, everyone still waiting gets 1 worse (10 = critical),
 *  3. patients whose arrival time has come enter the waiting room,
 *  4. each doctor who is on shift and free takes the most urgent patient,
 *     and the visit is added to that doctor's schedule.
 */
class Hospital {
public:
    static constexpr int kMinDegree = 3;      ///< t for both B-trees
    static constexpr int kWorsenEvery = 15;   ///< minutes between condition drops

    /**
     * @brief Creates an empty hospital.
     * @param startTime Starting clock time in minutes since midnight.
     */
    explicit Hospital(int startTime);

    /**
     * @brief Loads doctors into the doctor B-tree.
     * @param path CSV file, one doctor per line.
     * @return Counts of loaded and skipped lines.
     */
    LoadResult loadDoctors(const std::string& path);

    /**
     * @brief Loads patients into the patient B-tree. Patients enter the waiting
     *        room later, once the clock reaches their arrival time.
     * @param path CSV file, one patient per line.
     * @return Counts of loaded and skipped lines.
     */
    LoadResult loadPatients(const std::string& path);

    /**
     * @brief Moves time forward and runs one round of the simulation.
     * @param minutes How far to move the clock.
     */
    void step(int minutes);

    /**
     * @brief Builds what the window should show right now.
     * @return Clock, waiting list (most urgent first) and current visits.
     */
    DisplayState display() const;

    /**
     * @brief Looks up a patient record in the patient B-tree.
     * @param name Full name.
     * @param age Age in years.
     * @param birthday Date of birth, YYYY-MM-DD.
     * @return A copy of the record, or std::nullopt if there is none.
     */
    std::optional<Patient> findPatient(const std::string& name, int age,
                                       const std::string& birthday) const;

    /**
     * @brief Finds every patient and doctor with a name, plus what they're doing now.
     * @param name Full name to search for (capital letters don't matter).
     * @return Lines of text to show, one block per match; empty if nobody matches.
     */
    std::vector<std::string> lookup(const std::string& name) const;

    /**
     * @brief Every appointment a doctor has had so far, oldest first.
     *
     * If two doctors share a name, the schedule of the first one (in key
     * order) that has any appointments is returned.
     *
     * @param name Full name to search for (capital letters don't matter).
     * @return The doctor's appointments; empty if no doctor has that name or
     *         they haven't seen anyone yet (and always empty for a patient's name).
     */
    std::vector<Appointment> lookupSchedule(const std::string& name) const;

    /**
     * @brief Current simulation time.
     * @return Minutes since midnight of day one.
     */
    int time() const { return clock_; }

    /**
     * @brief How many patients have been treated and sent home.
     * @return Number of finished visits.
     */
    std::size_t dischargedCount() const { return discharged_; }

private:
    /// @brief Step 1: ends every visit whose time is up and counts those patients as discharged.
    void finishVisits();

    /// @brief Step 3: moves patients whose arrival time has come into the waiting room.
    void admitArrivals();

    /**
     * @brief Step 4: each free, on-shift doctor takes the most urgent waiting patient.
     *
     * Each new visit goes into visits_ (current visits) and schedules_
     * (the doctor's permanent history).
     */
    void assignDoctors();

    /**
     * @brief Whether a doctor is already seeing someone.
     * @param d Doctor to check (compared by key).
     * @return true if d appears in visits_.
     */
    bool busy(const Doctor& d) const;

    DoctorDB doctors_;                    ///< Doctor records (B-tree).
    BTree<Patient> patients_;             ///< Patient records (B-tree).
    PatientQueue waiting_;                ///< Waiting room, most urgent on top (heap).
    std::vector<Treatment> visits_;       ///< Patients being seen right now.

    /// Every appointment each doctor has had, oldest first. Kept here rather
    /// than inside Doctor because DoctorDB only hands out copies of doctors.
    /// Keyed by Doctor, whose operator< compares only (name, age, dob).
    std::map<Doctor, std::vector<Appointment>> schedules_;

    int clock_;                           ///< Minutes since midnight of day one.
    int lastChecked_ = -1;                ///< Arrivals up to this time are already in.
    std::size_t discharged_ = 0;          ///< Patients treated and sent home.
};
