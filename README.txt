SMART STUDENT ACADEMIC ASSISTANT
================================

PROJECT CONTENTS
- C_Program/main.c                  Original C program and DSA algorithms
- C_Program/Smart Student Academic Assistant.cbp
                                    Code::Blocks project file
- Frontend/index.html               Dashboard structure
- Frontend/style.css                Dashboard styling and themes
- Frontend/script.js                Dashboard interactions and API requests
- flask_backend/app.py              Flask API and C-program integration
- Database/smart_student.db         Main SQLite database
- Database/smart_student_prepared.db Backup database
- sqlite/                           SQLite source files included with the project

DATABASE RECORDS
- 15 students
- 60 subject records
- 46 assignment records
- 36 topics
- Topic progress is maintained separately for every student.
- Study history is maintained separately for every student.

REQUIREMENTS
- Windows 10/11
- Python 3
- Flask and Flask-CORS
- GCC/MinGW C compiler (normally included with Code::Blocks)
- Chrome, Edge or another modern browser

RUNNING THE WEB APPLICATION (WINDOWS)
1. Extract the ZIP file. Keep the folder structure unchanged.
2. Open Command Prompt and move into the backend folder:
   cd "PATH_TO_PROJECT\flask_backend"
3. Install the Python dependencies:
   python -m pip install flask flask-cors
4. Start the backend:
   python app.py
5. Keep the Command Prompt window open.
6. Open Frontend\index.html in Chrome or Edge.

The dashboard loads student records from Database/smart_student.db through Flask.
Select a student to view that student's subjects, marks, assignments, topic
progress and study history. Changes made through the dashboard are saved in
the same database.

If a student is inserted directly into SQLite while the dashboard is open,
open Student profile and click "Refresh list" to load the new record. The
student selector is also refreshed whenever the application is opened.

The topic dependency graph is generated from the 36 topics and dependency
edges emitted by the C program's adjacency matrix. Choose a subject or starting
topic, then run BFS/DFS to highlight the visited topics.

C PROGRAM INTEGRATION
The Flask backend runs the compiled C program for these operations:
- Breadth-first search (BFS) and depth-first search (DFS) on the topic graph.
- Checking prerequisites for a selected topic using that student's progress.
- Suggesting incomplete next topics using the topic dependency graph.
- Selecting the next assignment using the C priority queue.

Personalised recommendation cards use the selected student's current subject
marks, pending assignments and topic completion records. Topic progress and
study history remain independent for each student.

The backend compiles C_Program\main.c together with sqlite\sqlite3.c into
C_Program\main_api.exe when needed.
A GCC/MinGW compiler must be available on PATH or in a standard Code::Blocks
MinGW installation folder. If the compiler cannot be found, open the Code::Blocks
project, build it, and ensure the MinGW\bin folder is available to the backend.

RUNNING THE ORIGINAL C CONSOLE PROGRAM
1. Open C_Program\Smart Student Academic Assistant.cbp in Code::Blocks.
2. Build and run the project.
3. Enter the student's ID, name, course, semester and section. Enter subject
   details when prompted. The C program saves the student profile and each
   subject record to the same Database\smart_student.db used by Flask.
4. After the C program finishes, open Student profile in the web dashboard and
   click "Refresh list". The newly added or updated student can then be selected.

If the entered student ID already exists, the C program updates that student's
profile. A subject with the same student ID and subject ID is updated rather
than duplicated.
TROUBLESHOOTING
- If Python reports that Flask is missing, run:
  python -m pip install flask flask-cors
- If a C feature reports that a compiler is missing, verify the Code::Blocks
  MinGW\bin folder and add it to the system PATH, then restart Flask.
- Do not rename or move the Database, C_Program, Frontend or flask_backend folders.
- Keep the database and project ZIP private because the database contains student
  records.
