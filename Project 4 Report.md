1. How does your new simulation work? Describe each new component.
The patient and doctor lookup feature allows the user to type a name and view information about that person. The user types in the full name, for example "Scott Wagner," and presses Enter. Information about that person shows on the screen. The user presses Esc to clear the search. This feature works by going through each of the B-trees to find the name in question.

The visual schedule for doctors is pulled up with the rest of the lookup information. It shows every appointment the doctor has had so far, as well as the start and end times for each. During the Hospital::assignDoctors() method, each appointment is saved as a Treatment to the vector visits_, but also the map of Appointment vectors schedules_. This new data structure keeps a separate vector of Appointment structs for each doctor, which can grow as necessary. When the lookup is performed, the schedule is printed at the lower-right of the screen, showing only the most recent few appointments in the interest of space.

When a patient's visit ends, they're discharged from the hospital and their record is removed from the patient B-tree. Doctors can also be removed from the doctor B-tree with DoctorDB::remove, using their name, age and date of birth.

2. What was each team members contribution?

Joseph Mire added the patient and doctor lookup feature.
Matthew Carter added the B-tree delete and worked on polishing the code.
Daniel Healy wrote code for the doctors' visual schedules.

