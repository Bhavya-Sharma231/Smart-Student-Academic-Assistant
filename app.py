from flask import Flask, jsonify, request
from flask_cors import CORS
import sqlite3
import subprocess
import shutil
import os
from pathlib import Path
from datetime import datetime
from contextlib import contextmanager

app = Flask(__name__)
CORS(app)

BASE_DIR = Path(__file__).resolve().parent.parent
DB_PATH = BASE_DIR / "Database" / "smart_student.db"
C_PROGRAM_DIR = BASE_DIR / "C_Program"
C_SOURCE = C_PROGRAM_DIR / "main.c"
C_EXECUTABLE = C_PROGRAM_DIR / ("main_api.exe" if os.name == "nt" else "main_api")


def get_db_connection():
    connection = sqlite3.connect(DB_PATH)
    connection.row_factory = sqlite3.Row
    connection.execute("PRAGMA foreign_keys = ON")
    return connection


@contextmanager
def db_connection():
    connection = get_db_connection()
    try:
        yield connection
        connection.commit()
    except Exception:
        connection.rollback()
        raise
    finally:
        connection.close()


def initialize_database():
    """Add student-specific topic progress and study-history tables safely."""
    with db_connection() as connection:
        connection.execute("""
            CREATE TABLE IF NOT EXISTS student_topic_progress (
                sid INTEGER NOT NULL,
                topic_id INTEGER NOT NULL,
                status INTEGER NOT NULL DEFAULT 0,
                PRIMARY KEY (sid, topic_id),
                FOREIGN KEY (sid) REFERENCES student(sid) ON DELETE CASCADE,
                FOREIGN KEY (topic_id) REFERENCES topic(topic_id) ON DELETE CASCADE
            )
        """)
        connection.execute("""
            CREATE TABLE IF NOT EXISTS student_study_history (
                history_id INTEGER PRIMARY KEY AUTOINCREMENT,
                sid INTEGER NOT NULL,
                topic_name TEXT NOT NULL,
                created_at TEXT NOT NULL,
                FOREIGN KEY (sid) REFERENCES student(sid) ON DELETE CASCADE
            )
        """)
        # Preserve the existing 36-topic catalogue while giving each student
        # an independent progress record for every topic.
        connection.execute("""
            INSERT OR IGNORE INTO student_topic_progress (sid, topic_id, status)
            SELECT student.sid, topic.topic_id, 0
            FROM student CROSS JOIN topic
        """)


def error_response(message, status=400):
    return jsonify({"status": "error", "error": message}), status


def student_exists(connection, sid):
    return connection.execute("SELECT 1 FROM student WHERE sid = ?", (sid,)).fetchone() is not None


def find_c_compiler():
    candidates = [
        shutil.which("gcc"),
        shutil.which("mingw32-gcc"),
        r"C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe",
        r"C:\Program Files (x86)\CodeBlocks\MinGW\bin\gcc.exe",
        r"C:\Program Files\CodeBlocks\MinGW\bin\mingw32-gcc.exe",
        r"C:\Program Files (x86)\CodeBlocks\MinGW\bin\mingw32-gcc.exe",
    ]
    for candidate in candidates:
        if candidate and (os.path.isfile(candidate) or shutil.which(candidate)):
            return candidate
    return None


def ensure_c_executable():
    if not C_SOURCE.exists():
        raise RuntimeError("C source file not found at C_Program/main.c.")
    SQLITE_SOURCE = BASE_DIR / "sqlite" / "sqlite3.c"
    newest_source_time = max(C_SOURCE.stat().st_mtime, SQLITE_SOURCE.stat().st_mtime)
    if C_EXECUTABLE.exists() and C_EXECUTABLE.stat().st_mtime >= newest_source_time:
        return
    compiler = find_c_compiler()
    if not compiler:
        raise RuntimeError(
            "A C compiler was not found. Install/use the MinGW compiler included with Code::Blocks, "
            "then rebuild the project, or add its MinGW\\\\bin folder to PATH."
        )
    SQLITE_INCLUDE = BASE_DIR / "sqlite"
    command = [
        compiler, "-std=c99", "-O0", "-I", str(SQLITE_INCLUDE),
        str(C_SOURCE), str(SQLITE_SOURCE), "-o", str(C_EXECUTABLE)
    ]
    result = subprocess.run(command, cwd=str(C_PROGRAM_DIR), capture_output=True, text=True, timeout=120)
    if result.returncode != 0:
        raise RuntimeError("Could not compile main.c: " + (result.stderr.strip() or result.stdout.strip()))


def run_c_traversal(kind, start_topic_id):
    ensure_c_executable()
    flag = "--bfs" if kind == "bfs" else "--dfs"
    result = subprocess.run(
        [str(C_EXECUTABLE), flag, str(start_topic_id)],
        cwd=str(C_PROGRAM_DIR),
        capture_output=True,
        text=True,
        timeout=10
    )
    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "The C traversal program failed.")
    return [line.strip() for line in result.stdout.splitlines() if line.strip()]


def run_c_topic_query(kind, topic_id, statuses):
    """Run prerequisite/next-topic graph logic in the original C program."""
    ensure_c_executable()
    flag = "--prerequisites" if kind == "prerequisites" else "--next-topics"
    payload = "\n".join(str(int(value)) for value in statuses) + "\n"
    result = subprocess.run(
        [str(C_EXECUTABLE), flag, str(topic_id)], input=payload,
        cwd=str(C_PROGRAM_DIR), capture_output=True, text=True, timeout=10
    )
    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "The topic graph query failed.")
    if kind == "prerequisites":
        return [{"topic_id": int(parts[1]), "completed": parts[2] == "1"}
                for line in result.stdout.splitlines() if line.startswith("PREREQ:")
                for parts in [line.split(":")]]
    return [int(line.split(":", 1)[1]) for line in result.stdout.splitlines() if line.startswith("NEXT:")]


def run_c_topic_graph():
    """Read the authoritative topic catalogue and adjacency matrix from C."""
    ensure_c_executable()
    result = subprocess.run(
        [str(C_EXECUTABLE), "--graph"],
        cwd=str(C_PROGRAM_DIR), capture_output=True, text=True, timeout=10
    )
    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "The C topic graph could not be loaded.")
    nodes, edges = [], []
    for line in result.stdout.splitlines():
        if line.startswith("NODE:"):
            parts = line[5:].split("|", 2)
            if len(parts) == 3:
                nodes.append({
                    "topic_id": int(parts[0]),
                    "subject": parts[1],
                    "topic_name": parts[2]
                })
        elif line.startswith("EDGE:"):
            parts = line[5:].split("|", 1)
            if len(parts) == 2:
                edges.append({"from": int(parts[0]), "to": int(parts[1])})
    if len(nodes) != 36:
        raise RuntimeError(f"C returned {len(nodes)} topics; expected 36.")
    return {"nodes": nodes, "edges": edges}


def run_c_priority_queue(assignments):
    """Pass pending assignment IDs/priorities through the C priority queue."""
    if not assignments:
        return None
    if len(assignments) > 10:
        raise RuntimeError("The C priority queue currently supports up to 10 assignments at a time.")
    ensure_c_executable()
    input_text = str(len(assignments)) + "\n" + "".join(
        f"{item['assignment_id']} {item['priority']}\n" for item in assignments
    )
    result = subprocess.run(
        [str(C_EXECUTABLE), "--next-priority"],
        input=input_text,
        cwd=str(C_PROGRAM_DIR),
        capture_output=True,
        text=True,
        timeout=10
    )
    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "The C priority queue failed.")
    for line in result.stdout.splitlines():
        if line.startswith("NEXT_ID:"):
            return int(line.split(":", 1)[1].strip())
    raise RuntimeError("The C priority queue did not return an assignment ID.")


@app.route("/")
def home():
    return jsonify({
        "message": "Smart Student Academic Assistant Backend is Running!",
        "database": str(DB_PATH),
        "c_source": str(C_SOURCE)
    })


@app.route("/api/db-test")
def db_test():
    try:
        with db_connection() as connection:
            tables = [row["name"] for row in connection.execute("""
                SELECT name FROM sqlite_master
                WHERE type = 'table' AND name NOT LIKE 'sqlite_%'
                ORDER BY name
            """).fetchall()]
        return jsonify({"message": "Database connected successfully!", "status": "success", "tables": tables})
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/students", methods=["GET", "POST"])
def get_students():
    try:
        if request.method == "POST":
            data = request.get_json(silent=True) or {}
            try:
                sid = int(data.get("sid"))
                sem = int(data.get("sem", 0))
            except (TypeError, ValueError):
                return error_response("Student ID and semester must be valid numbers.")
            name = str(data.get("name", "")).strip()
            course = str(data.get("course", "")).strip()
            sec = str(data.get("sec", "")).strip()
            if sid <= 0 or not name:
                return error_response("A positive student ID and full name are required.")
            with db_connection() as connection:
                connection.execute("""
                    INSERT INTO student (sid, name, course, sem, sec)
                    VALUES (?, ?, ?, ?, ?)
                    ON CONFLICT(sid) DO UPDATE SET
                        name=excluded.name, course=excluded.course,
                        sem=excluded.sem, sec=excluded.sec
                """, (sid, name, course, sem, sec))
            return jsonify({"status": "success", "message": "Student record saved.", "student": {
                "sid": sid, "name": name, "course": course, "sem": sem, "sec": sec
            }}), 201

        with db_connection() as connection:
            students = [dict(row) for row in connection.execute("""
                SELECT sid, name, course, sem, sec FROM student ORDER BY name
            """).fetchall()]
        return jsonify({"status": "success", "total_students": len(students), "students": students})
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/students/<int:sid>")
def get_student(sid):
    with db_connection() as connection:
        row = connection.execute(
            "SELECT sid, name, course, sem, sec FROM student WHERE sid = ?", (sid,)
        ).fetchone()
    if row is None:
        return error_response("Student not found.", 404)
    return jsonify({"status": "success", "student": dict(row)})


@app.route("/api/students/<int:sid>/subjects", methods=["GET", "POST"])
def student_subjects(sid):
    try:
        with db_connection() as connection:
            if not student_exists(connection, sid):
                return error_response("Student not found.", 404)
            if request.method == "POST":
                data = request.get_json(silent=True) or {}
                name = str(data.get("subname", "")).strip()
                marks = data.get("marks")
                if not name or marks is None:
                    return error_response("Subject name and marks are required.")
                marks = float(marks)
                if not 0 <= marks <= 100:
                    return error_response("Marks must be between 0 and 100.")
                next_id = connection.execute(
                    "SELECT COALESCE(MAX(subid), 0) + 1 FROM subject WHERE sid = ?", (sid,)
                ).fetchone()[0]
                connection.execute(
                    "INSERT INTO subject (sid, subid, subname, marks) VALUES (?, ?, ?, ?)",
                    (sid, next_id, name, marks)
                )
                return jsonify({"status": "success", "message": "Subject added.", "subid": next_id}), 201
            rows = [dict(row) for row in connection.execute("""
                SELECT subid, subname, marks FROM subject WHERE sid = ? ORDER BY subid
            """, (sid,)).fetchall()]
        return jsonify({"status": "success", "student_id": sid, "total_subjects": len(rows), "subjects": rows})
    except (ValueError, TypeError):
        return error_response("Marks must be a valid number.")
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/students/<int:sid>/subjects/<int:subid>", methods=["DELETE"])
def delete_subject(sid, subid):
    with db_connection() as connection:
        cursor = connection.execute("DELETE FROM subject WHERE sid = ? AND subid = ?", (sid, subid))
        if cursor.rowcount == 0:
            return error_response("Subject not found.", 404)
    return jsonify({"status": "success", "message": "Subject deleted."})


@app.route("/api/students/<int:sid>/assignments", methods=["GET", "POST"])
def student_assignments(sid):
    try:
        with db_connection() as connection:
            if not student_exists(connection, sid):
                return error_response("Student not found.", 404)
            if request.method == "POST":
                data = request.get_json(silent=True) or {}
                subject = str(data.get("subject", "")).strip()
                title = str(data.get("title", "")).strip()
                deadline = int(data.get("deadline", -1))
                difficulty = int(data.get("difficulty", 0))
                if not subject or not title or deadline < 0 or not 1 <= difficulty <= 5:
                    return error_response("Enter a subject, title, non-negative deadline and difficulty from 1 to 5.")
                priority = 1 if deadline <= 2 else 2 if deadline <= 5 else 3
                cursor = connection.execute("""
                    INSERT INTO assignment (sid, subject, title, deadline, difficulty, status, priority)
                    VALUES (?, ?, ?, ?, ?, 'Pending', ?)
                """, (sid, subject, title, deadline, difficulty, priority))
                assignment_id = cursor.lastrowid
                return jsonify({"status": "success", "message": "Assignment added.", "assignment_id": assignment_id}), 201
            rows = [dict(row) for row in connection.execute("""
                SELECT assignment_id, subject, title, deadline, difficulty, status, priority
                FROM assignment WHERE sid = ? ORDER BY assignment_id
            """, (sid,)).fetchall()]
        return jsonify({"status": "success", "student_id": sid, "total_assignments": len(rows), "assignments": rows})
    except (ValueError, TypeError):
        return error_response("Deadline and difficulty must be valid whole numbers.")
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/students/<int:sid>/assignments/<int:assignment_id>", methods=["PATCH", "DELETE"])
def update_assignment(sid, assignment_id):
    with db_connection() as connection:
        if request.method == "DELETE":
            cursor = connection.execute(
                "DELETE FROM assignment WHERE sid = ? AND assignment_id = ?", (sid, assignment_id)
            )
            if cursor.rowcount == 0:
                return error_response("Assignment not found.", 404)
            return jsonify({"status": "success", "message": "Assignment deleted."})
        data = request.get_json(silent=True) or {}
        status = str(data.get("status", "")).strip()
        if status not in ("Pending", "Completed"):
            return error_response("Status must be Pending or Completed.")
        cursor = connection.execute(
            "UPDATE assignment SET status = ? WHERE sid = ? AND assignment_id = ?",
            (status, sid, assignment_id)
        )
        if cursor.rowcount == 0:
            return error_response("Assignment not found.", 404)
    return jsonify({"status": "success", "message": "Assignment updated."})


@app.route("/api/students/<int:sid>/assignments/process-next", methods=["POST"])
def process_next_assignment(sid):
    try:
        with db_connection() as connection:
            if not student_exists(connection, sid):
                return error_response("Student not found.", 404)
            pending = [dict(row) for row in connection.execute("""
                SELECT assignment_id, subject, title, deadline, difficulty, status, priority
                FROM assignment
                WHERE sid = ? AND status != 'Completed'
                ORDER BY assignment_id
            """, (sid,)).fetchall()]
            if not pending:
                return error_response("There are no pending assignments.", 404)

            # Ensure priority is present and matches the C program's deadline rule.
            for item in pending:
                item["priority"] = int(item["priority"] if item["priority"] is not None
                                       else (1 if item["deadline"] <= 2 else 2 if item["deadline"] <= 5 else 3))
            selected_id = run_c_priority_queue(pending)
            connection.execute("""
                UPDATE assignment SET status = 'Completed'
                WHERE sid = ? AND assignment_id = ?
            """, (sid, selected_id))
            selected = next(item for item in pending if item["assignment_id"] == selected_id)

        return jsonify({
            "status": "success",
            "engine": "C priority queue",
            "processed_assignment_id": selected_id,
            "title": selected["title"],
            "priority": selected["priority"]
        })
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/topics")
def get_topics():
    with db_connection() as connection:
        rows = [dict(row) for row in connection.execute("""
            SELECT topic_id, subject, topic_name, status FROM topic ORDER BY topic_id
        """).fetchall()]
    return jsonify({"status": "success", "total_topics": len(rows), "topics": rows})


@app.route("/api/students/<int:sid>/topics")
def get_student_topics(sid):
    with db_connection() as connection:
        if not student_exists(connection, sid):
            return error_response("Student not found.", 404)
        connection.execute("""
            INSERT OR IGNORE INTO student_topic_progress (sid, topic_id, status)
            SELECT ?, topic_id, 0 FROM topic
        """, (sid,))
        rows = [dict(row) for row in connection.execute("""
            SELECT t.topic_id, t.subject, t.topic_name, p.status
            FROM topic t
            JOIN student_topic_progress p ON p.topic_id = t.topic_id AND p.sid = ?
            ORDER BY t.topic_id
        """, (sid,)).fetchall()]
    return jsonify({"status": "success", "student_id": sid, "total_topics": len(rows), "topics": rows})


@app.route("/api/students/<int:sid>/topics/<int:topic_id>", methods=["PUT"])
def set_topic_progress(sid, topic_id):
    data = request.get_json(silent=True) or {}
    status = 1 if data.get("status") in (1, True, "completed", "Completed") else 0
    with db_connection() as connection:
        if not student_exists(connection, sid):
            return error_response("Student not found.", 404)
        topic_exists = connection.execute("SELECT 1 FROM topic WHERE topic_id = ?", (topic_id,)).fetchone()
        if not topic_exists:
            return error_response("Topic not found.", 404)
        connection.execute("""
            INSERT INTO student_topic_progress (sid, topic_id, status) VALUES (?, ?, ?)
            ON CONFLICT(sid, topic_id) DO UPDATE SET status = excluded.status
        """, (sid, topic_id, status))
    return jsonify({"status": "success", "topic_id": topic_id, "completed": bool(status)})


@app.route("/api/students/<int:sid>/history", methods=["GET", "POST", "DELETE"])
def student_history(sid):
    with db_connection() as connection:
        if not student_exists(connection, sid):
            return error_response("Student not found.", 404)
        if request.method == "POST":
            data = request.get_json(silent=True) or {}
            topic_name = str(data.get("topic_name", "")).strip()
            if not topic_name:
                return error_response("Topic name is required.")
            connection.execute("""
                INSERT INTO student_study_history (sid, topic_name, created_at)
                VALUES (?, ?, ?)
            """, (sid, topic_name, datetime.now().isoformat(timespec="seconds")))
            # Keep the stack bounded to the most recent 10 entries.
            connection.execute("""
                DELETE FROM student_study_history
                WHERE sid = ? AND history_id NOT IN (
                    SELECT history_id FROM student_study_history
                    WHERE sid = ? ORDER BY history_id DESC LIMIT 10
                )
            """, (sid, sid))
            return jsonify({"status": "success", "message": "Study topic added to history."}), 201
        if request.method == "DELETE":
            row = connection.execute("""
                SELECT history_id, topic_name FROM student_study_history
                WHERE sid = ? ORDER BY history_id DESC LIMIT 1
            """, (sid,)).fetchone()
            if row is None:
                return error_response("Study history is empty.", 404)
            connection.execute("DELETE FROM student_study_history WHERE history_id = ?", (row["history_id"],))
        rows = [dict(row) for row in connection.execute("""
            SELECT history_id, topic_name, created_at FROM student_study_history
            WHERE sid = ? ORDER BY history_id DESC LIMIT 10
        """, (sid,)).fetchall()]
    return jsonify({"status": "success", "history": rows})


@app.route("/api/students/<int:sid>/topics/<int:topic_id>/prerequisites", methods=["GET"])
def topic_prerequisites(sid, topic_id):
    try:
        with db_connection() as connection:
            if not student_exists(connection, sid):
                return error_response("Student not found.", 404)
            rows = connection.execute("""
                SELECT topic_id, status FROM student_topic_progress
                WHERE sid = ? ORDER BY topic_id
            """, (sid,)).fetchall()
            statuses = [int(row["status"]) for row in rows]
            if len(statuses) != 36:
                return error_response("Topic progress is incomplete for this student.", 500)
        if not 1 <= topic_id <= 36:
            return error_response("Topic ID must be between 1 and 36.")
        result = run_c_topic_query("prerequisites", topic_id, statuses)
        return jsonify({"status": "success", "topic_id": topic_id, "prerequisites": result, "engine": "C"})
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/students/<int:sid>/topics/<int:topic_id>/next", methods=["GET"])
def next_topics(sid, topic_id):
    try:
        with db_connection() as connection:
            if not student_exists(connection, sid):
                return error_response("Student not found.", 404)
            rows = connection.execute("""
                SELECT topic_id, status FROM student_topic_progress
                WHERE sid = ? ORDER BY topic_id
            """, (sid,)).fetchall()
            statuses = [int(row["status"]) for row in rows]
            if len(statuses) != 36:
                return error_response("Topic progress is incomplete for this student.", 500)
        if not 1 <= topic_id <= 36:
            return error_response("Topic ID must be between 1 and 36.")
        result = run_c_topic_query("next", topic_id, statuses)
        return jsonify({"status": "success", "topic_id": topic_id, "next_topics": result, "engine": "C"})
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/topic-graph")
def topic_graph():
    try:
        graph_data = run_c_topic_graph()
        subject = request.args.get("subject", "").strip()
        if subject and subject.lower() != "all":
            graph_data["nodes"] = [
                node for node in graph_data["nodes"] if node["subject"] == subject
            ]
            visible_ids = {node["topic_id"] for node in graph_data["nodes"]}
            graph_data["edges"] = [
                edge for edge in graph_data["edges"]
                if edge["from"] in visible_ids and edge["to"] in visible_ids
            ]
        return jsonify({
            "status": "success",
            "total_topics": len(graph_data["nodes"]),
            "nodes": graph_data["nodes"],
            "edges": graph_data["edges"],
            "engine": "C"
        })
    except Exception as exc:
        return error_response(str(exc), 500)


@app.route("/api/topics/<kind>", methods=["POST"])
def topic_traversal(kind):
    if kind not in ("bfs", "dfs"):
        return error_response("Traversal must be bfs or dfs.", 404)
    data = request.get_json(silent=True) or {}
    try:
        start_topic_id = int(data.get("start_topic_id", 1))
        if not 1 <= start_topic_id <= 36:
            return error_response("Starting topic ID must be between 1 and 36.")
        traversal = run_c_traversal(kind, start_topic_id)
        return jsonify({
            "status": "success",
            "algorithm": kind.upper(),
            "engine": "C",
            "start_topic_id": start_topic_id,
            "traversal": traversal
        })
    except Exception as exc:
        return error_response(str(exc), 500)


# Apply schema additions when Flask starts.
initialize_database()

if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=True)
