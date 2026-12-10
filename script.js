/*
  Smart Student Academic Assistant
  Live mode: student, subject, assignment, topic progress and study history data
  are loaded from Flask/SQLite. BFS and DFS are executed by the C program.
*/
const API_BASE = "http://127.0.0.1:5000/api";
const API_MODE = true;
const $ = (id) => document.getElementById(id);

let state = {
  students: [],
  student: null,
  subjects: [],
  assignments: [],
  history: [],
  topics: [],
  completedTopics: [],
  graphNodes: [],
  graphEdges: [],
  visitedTopicIds: []
};
let toastTimer;

function showToast(message) {
  const toast = $("toast");
  toast.textContent = message;
  toast.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.classList.remove("show"), 2800);
}

function escapeHTML(value) {
  return String(value ?? "").replace(/[&<>"']/g, ch => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  }[ch]));
}

async function apiRequest(path, options = {}) {
  const response = await fetch(API_BASE + path, {
    headers: { "Content-Type": "application/json" },
    ...options
  });
  const data = await response.json().catch(() => ({}));
  if (!response.ok) {
    throw new Error(data.error || data.message || `Request failed (${response.status})`);
  }
  return data;
}

function average() {
  return state.subjects.length
    ? state.subjects.reduce((total, subject) => total + Number(subject.marks || 0), 0) / state.subjects.length
    : 0;
}

function priority(assignment) {
  if (assignment.priority !== undefined && assignment.priority !== null) {
    return Number(assignment.priority);
  }
  const days = Number(assignment.deadline);
  return days <= 2 ? 1 : days <= 5 ? 2 : 3;
}

function priorityName(value) {
  return value === 1 ? "High" : value === 2 ? "Medium" : "Low";
}

function pendingAssignments() {
  return state.assignments.filter(assignment => assignment.status !== "Completed");
}

async function fetchStudents() {
  const data = await apiRequest("/students");
  state.students = data.students || [];
  if (!state.students.length) throw new Error("No student records are available.");

  $("studentSelect").innerHTML = state.students.map(student =>
    `<option value="${student.sid}">${escapeHTML(student.name)} · ${student.sid}</option>`
  ).join("");

  const savedId = localStorage.getItem("ssa_selected_student");
  const defaultStudent = state.students.find(student => String(student.sid) === savedId)
    || state.students.find(student => Number(student.sid) === 2510320436)
    || state.students[0];

  await loadStudent(defaultStudent.sid);
}

async function loadStudent(sid) {
  const student = state.students.find(item => String(item.sid) === String(sid));
  if (!student) throw new Error("Selected student was not found.");

  state.student = student;
  localStorage.setItem("ssa_selected_student", String(student.sid));
  $("studentSelect").value = String(student.sid);

  const results = await Promise.all([
    apiRequest(`/students/${student.sid}/subjects`),
    apiRequest(`/students/${student.sid}/assignments`),
    apiRequest(`/students/${student.sid}/topics`),
    apiRequest(`/students/${student.sid}/history`)
  ]);

  state.subjects = results[0].subjects || [];
  state.assignments = results[1].assignments || [];
  state.topics = results[2].topics || [];
  state.history = (results[3].history || []).map(item => item.topic_name);
  state.completedTopics = state.topics.filter(topic => Number(topic.status) === 1).map(topic => topic.topic_name);

  renderAll();
}

function renderAll() {
  renderStudent();
  renderDashboard();
  renderSubjects();
  renderAssignments();
  renderHistory();
  renderTopics();
  renderRecommendations();
}

function renderStudent() {
  const student = state.student;
  if (!student) return;

  $("studentId").value = student.sid;
  $("studentName").value = student.name;
  $("studentCourse").value = student.course || "";
  $("studentSemester").value = student.sem ?? "";
  $("studentSection").value = student.sec || "";
  $("profileNameHeading").textContent = student.name;
  $("profileCourseHeading").textContent = `${student.course || ""} · Semester ${student.sem || ""}`;
  document.querySelector(".profile-mini strong").textContent = student.name;
  document.querySelector(".profile-mini small").textContent = `${student.course || ""} · Semester ${student.sem || ""}`;
  document.querySelector(".welcome-row h2").innerHTML =
    `Welcome back, <span>${escapeHTML(student.name.split(" ")[0])}!</span> <span class="wave">✦</span>`;
}

function renderDashboard() {
  const avg = average();
  const pending = pendingAssignments();
  const completedCount = state.completedTopics.length;

  $("averageStat").innerHTML = `${avg.toFixed(1)}<small>%</small>`;
  $("subjectCountStat").textContent = state.subjects.length;
  $("pendingStat").textContent = pending.length;
  $("topicsStat").innerHTML = `${completedCount}<small>/ 36</small>`;
  $("assignmentNavCount").textContent = pending.length;

  $("chartBars").innerHTML = state.subjects.length
    ? state.subjects.map(subject => `
      <div class="chart-column">
        <span class="bar-value">${Number(subject.marks).toFixed(0)}</span>
        <div class="bar-track"><div class="bar-fill" style="height:${Math.max(0, Math.min(100, Number(subject.marks)))}%"></div></div>
        <span class="bar-label">${escapeHTML(subject.subname.length > 11 ? subject.subname.slice(0, 10) + "…" : subject.subname)}</span>
      </div>`).join("")
    : `<p class="muted">No subject records available.</p>`;

  const topAssignments = [...pending].sort((a, b) =>
    priority(a) - priority(b) || Number(a.deadline) - Number(b.deadline)
  ).slice(0, 3);

  $("priorityList").innerHTML = topAssignments.length
    ? topAssignments.map(assignment => `
      <div class="priority-item">
        <div class="priority-mark">!</div>
        <div><strong>${escapeHTML(assignment.title)}</strong>
        <small>${escapeHTML(assignment.subject)} · ${assignment.deadline} day(s) left</small></div>
        <span class="priority-pill">${priorityName(priority(assignment))}</span>
      </div>`).join("")
    : `<p class="muted">No pending assignments. Nice work!</p>`;

  $("recentHistory").innerHTML = state.history.slice(0, 3).map((topic, index) => `
    <div class="history-row"><div class="history-dot">${index === 0 ? "↶" : "✓"}</div>
      <div><strong>${escapeHTML(topic)}</strong><small>${index === 0 ? "Most recent topic" : "Earlier study topic"}</small></div>
    </div>`).join("") || `<p class="muted">Your study history is empty.</p>`;

  const weak = state.subjects.filter(subject => Number(subject.marks) <= 70)
    .sort((a, b) => Number(a.marks) - Number(b.marks));
  $("dashboardSuggestionTitle").textContent = weak.length
    ? `Give ${weak[0].subname} some attention`
    : "Keep your study momentum going";
  $("dashboardSuggestionText").textContent = weak.length
    ? `Your recorded marks are ${weak[0].marks}. Review this subject and add a study topic to your history.`
    : "Your current recorded marks are looking strong. Keep assignments and topic progress updated.";
  $("todayDate").textContent = new Date().toLocaleDateString(undefined, {
    day: "numeric", month: "short", year: "numeric"
  });
}

function renderSubjects() {
  const avg = average();
  $("subjectAverage").textContent = `${avg.toFixed(1)}%`;
  const sorted = [...state.subjects].sort((a, b) => Number(b.marks) - Number(a.marks));
  $("strongestSubject").textContent = sorted[0]?.subname || "—";
  $("weakestSubject").textContent = sorted.at(-1)?.subname || "—";

  let rows = [...state.subjects];
  const query = $("subjectSearch").value.toLowerCase();
  if (query) rows = rows.filter(subject =>
    subject.subname.toLowerCase().includes(query) || String(subject.subid).includes(query)
  );

  const sort = $("subjectSort").value;
  if (sort === "desc") rows.sort((a, b) => Number(b.marks) - Number(a.marks));
  if (sort === "asc") rows.sort((a, b) => Number(a.marks) - Number(b.marks));
  if (sort === "name") rows.sort((a, b) => a.subname.localeCompare(b.subname));

  $("subjectTable").innerHTML = rows.map(subject => `
    <tr>
      <td>${subject.subid}</td>
      <td><strong>${escapeHTML(subject.subname)}</strong></td>
      <td><span class="mark-number">${Number(subject.marks).toFixed(1)}</span>
        <span class="mark-meter"><i style="width:${Math.max(0, Math.min(100, subject.marks))}%"></i></span></td>
      <td><span class="status-tag ${subject.marks <= 70 ? "pending" : ""}">${subject.marks >= 85 ? "Strong" : subject.marks > 70 ? "Moderate" : "Needs attention"}</span></td>
      <td><button class="row-action delete-subject" data-id="${subject.subid}" title="Delete subject">×</button></td>
    </tr>`).join("") || `<tr><td colspan="5">No subject records found.</td></tr>`;
  $("subjectTableCount").textContent = `${rows.length} subject(s)`;
}

function renderAssignments() {
  const pending = pendingAssignments();
  const done = state.assignments.length - pending.length;
  $("assignmentPendingCount").textContent = pending.length;
  $("assignmentDoneCount").textContent = done;
  $("assignmentUrgentCount").textContent = pending.filter(item => priority(item) === 1).length;
  $("assignmentNavCount").textContent = pending.length;
  $("pendingStat").textContent = pending.length;

  const sorted = [...state.assignments].sort((a, b) =>
    priority(a) - priority(b) || Number(a.deadline) - Number(b.deadline)
  );

  $("assignmentTable").innerHTML = sorted.map(assignment => `
    <tr>
      <td><strong>${escapeHTML(assignment.title)}</strong><br><small class="muted">#${assignment.assignment_id}</small></td>
      <td>${escapeHTML(assignment.subject)}</td>
      <td>${assignment.deadline} day(s)</td>
      <td>${assignment.difficulty}/5</td>
      <td><span class="status-tag ${priority(assignment) === 1 ? "pending" : ""}">${priorityName(priority(assignment))}</span></td>
      <td><span class="status-tag ${assignment.status === "Completed" ? "" : "pending"}">${escapeHTML(assignment.status)}</span></td>
      <td>${assignment.status !== "Completed" ? `<button class="row-action complete-assignment" data-id="${assignment.assignment_id}" title="Mark completed">✓</button>` : ""}</td>
    </tr>`).join("") || `<tr><td colspan="7">No assignments yet.</td></tr>`;
}

function renderHistory() {
  $("stackVisual").innerHTML = state.history.length
    ? state.history.map((topic, index) => `<div class="stack-block">${escapeHTML(topic)} ${index === 0 ? "· TOP" : ""}</div>`).join("")
    : `<p class="muted">No topics in the stack. Add a topic to begin.</p>`;
  $("stackCount").textContent = `${state.history.length} topic(s)`;
  $("historyTimeline").innerHTML = state.history.map((topic, index) => `
    <div class="timeline-item"><div class="timeline-icon">${index === 0 ? "↶" : "✓"}</div>
      <div><strong>${escapeHTML(topic)}</strong><small>${index === 0 ? "Most recently added" : "Previously studied"}</small></div>
    </div>`).join("") || `<p class="muted">No study activity recorded.</p>`;
  $("recentHistory").innerHTML = state.history.slice(0, 3).map((topic, index) => `
    <div class="history-row"><div class="history-dot">${index === 0 ? "↶" : "✓"}</div>
      <div><strong>${escapeHTML(topic)}</strong><small>${index === 0 ? "Most recent topic" : "Earlier study topic"}</small></div>
    </div>`).join("") || `<p class="muted">Your study history is empty.</p>`;
}

function renderTopics() {
  state.completedTopics = state.topics.filter(topic => Number(topic.status) === 1).map(topic => topic.topic_name);
  const done = state.completedTopics.length;
  $("topicProgressText").textContent = `${done} / ${state.topics.length}`;
  $("topicProgressBar").style.width = `${state.topics.length ? done / state.topics.length * 100 : 0}%`;
  $("topicsStat").innerHTML = `${done}<small>/ ${state.topics.length}</small>`;

  const filter = $("topicSubjectFilter").value;
  const visible = state.topics.filter(topic => filter === "all" || topic.subject === filter);
  $("topicCards").innerHTML = visible.map(topic => `
    <div class="topic-card">
      <strong>${escapeHTML(topic.topic_name)}</strong>
      <small>${escapeHTML(topic.subject || "Topic")}</small>
      <div class="topic-done">${Number(topic.status) === 1 ? "✓ COMPLETED" : "○ NOT MARKED COMPLETE"}</div>
    </div>`).join("") || `<p class="muted">No topics found for this subject.</p>`;

  $("completedTopicName").innerHTML = `<option value="">Choose a topic</option>` +
    state.topics.filter(topic => Number(topic.status) !== 1).map(topic =>
      `<option value="${topic.topic_id}">${escapeHTML(topic.subject)} — ${escapeHTML(topic.topic_name)}</option>`
    ).join("");
}

function makeRecommendations() {
  const recommendations = [];
  const weak = state.subjects.filter(subject => Number(subject.marks) < 70)
    .sort((a, b) => Number(a.marks) - Number(b.marks));

  recommendations.push(weak.length
    ? { icon: "◎", title: "Focus on a weaker subject", text: `Review ${weak[0].subname}. Its current recorded mark is ${weak[0].marks}. Break the subject into smaller topics and add them to your study history.` }
    : { icon: "↗", title: "Maintain consistent performance", text: "Your recorded subject marks are above the weak-subject threshold. Continue revising regularly and keep your records updated." });

  const urgent = pendingAssignments().filter(item => priority(item) === 1)
    .sort((a, b) => Number(a.deadline) - Number(b.deadline));
  recommendations.push(urgent.length
    ? { icon: "◷", title: "Complete an urgent assignment", text: `${urgent[0].title} has ${urgent[0].deadline} day(s) remaining. It is classified as high priority.` }
    : { icon: "✓", title: "Assignment queue is under control", text: "There are no high-priority pending assignments for this student." });

  recommendations.push({
    icon: "⌘",
    title: "Build topic-by-topic progress",
    text: `${state.completedTopics.length} of ${state.topics.length} topics are marked complete for this student.`
  });
  return recommendations;
}

function renderRecommendations() {
  const recommendations = makeRecommendations();
  $("mainRecommendationTitle").textContent = recommendations[0].title;
  $("mainRecommendationText").textContent = recommendations[0].text;
  $("recommendationCards").innerHTML = recommendations.map(item => `
    <article class="recommendation-card"><div class="rec-icon">${item.icon}</div>
      <strong>${escapeHTML(item.title)}</strong><p>${escapeHTML(item.text)}</p>
    </article>`).join("");
}

function goTo(page) {
  document.querySelectorAll(".page").forEach(section => section.classList.toggle("active", section.id === `page-${page}`));
  document.querySelectorAll(".nav-link").forEach(button => button.classList.toggle("active", button.dataset.page === page));
  const titles = {
    dashboard: "Dashboard", student: "Student profile", subjects: "Subjects & marks",
    assignments: "Assignment manager", history: "Study history",
    topics: "Topic explorer", recommendations: "Recommendations"
  };
  $("pageTitle").textContent = titles[page] || "Dashboard";
  $("pageEyebrow").textContent = page === "dashboard" ? "YOUR ACADEMIC SPACE" : "SMART STUDENT ASSISTANT";
  $("sidebar").classList.remove("open");
  window.scrollTo({ top: 0, behavior: "smooth" });
}

/* Navigation and theme */
document.querySelectorAll(".nav-link").forEach(button => button.addEventListener("click", () => goTo(button.dataset.page)));
document.querySelectorAll("[data-go]").forEach(button => button.addEventListener("click", () => goTo(button.dataset.go)));
$("mobileMenu").addEventListener("click", () => $("sidebar").classList.toggle("open"));
$("themeToggle").addEventListener("click", () => {
  const next = document.documentElement.dataset.theme === "pink" ? "blue" : "pink";
  document.documentElement.dataset.theme = next;
  $("themeLabel").textContent = next === "pink" ? "Blue theme" : "Pink theme";
  $("themeIcon").textContent = next === "pink" ? "◐" : "◑";
  localStorage.setItem("studyflow_theme", next);
});
const savedTheme = localStorage.getItem("studyflow_theme") || "blue";
document.documentElement.dataset.theme = savedTheme;
$("themeLabel").textContent = savedTheme === "blue" ? "Pink theme" : "Blue theme";

/* Student switching */
$("studentSelect").addEventListener("change", async event => {
  try {
    await loadStudent(event.target.value);
    showToast(`Loaded records for ${state.student.name}.`);
  } catch (error) {
    showToast(error.message);
  }
});

/* Subjects: database-backed operations */
$("subjectSearch").addEventListener("input", renderSubjects);
$("subjectSort").addEventListener("change", renderSubjects);
$("weakSubjectsBtn").addEventListener("click", () => {
  $("subjectSearch").value = "";
  $("subjectSort").value = "asc";
  renderSubjects();
  showToast("Subjects arranged from lowest to highest marks.");
});
$("addSubjectBtn").addEventListener("click", () => {
  $("subjectModalTitle").textContent = "Add subject";
  $("newSubjectName").value = "";
  $("newSubjectMarks").value = "";
  $("subjectDialog").showModal();
});
$("subjectTable").addEventListener("click", async event => {
  const button = event.target.closest(".delete-subject");
  if (!button) return;
  if (!confirm("Delete this subject record?")) return;
  try {
    await apiRequest(`/students/${state.student.sid}/subjects/${button.dataset.id}`, { method: "DELETE" });
    const data = await apiRequest(`/students/${state.student.sid}/subjects`);
    state.subjects = data.subjects;
    renderAll();
    showToast("Subject deleted successfully.");
  } catch (error) { showToast(error.message); }
});
$("subjectModalForm").addEventListener("submit", async event => {
  if (event.submitter?.value === "cancel") return;
  event.preventDefault();
  const subname = $("newSubjectName").value.trim();
  const marks = Number($("newSubjectMarks").value);
  if (!subname || !Number.isFinite(marks) || marks < 0 || marks > 100) {
    showToast("Enter a valid subject name and marks between 0 and 100.");
    return;
  }
  try {
    await apiRequest(`/students/${state.student.sid}/subjects`, {
      method: "POST", body: JSON.stringify({ subname, marks })
    });
    state.subjects = (await apiRequest(`/students/${state.student.sid}/subjects`)).subjects;
    renderAll();
    $("subjectDialog").close();
    showToast("Subject saved successfully.");
  } catch (error) { showToast(error.message); }
});

/* Assignments: database-backed operations */
$("addAssignmentBtn").addEventListener("click", () => {
  $("newAssignmentSubject").value = "";
  $("newAssignmentTitle").value = "";
  $("newAssignmentDeadline").value = 3;
  $("newAssignmentDifficulty").value = 3;
  $("assignmentDialog").showModal();
});
$("assignmentModalForm").addEventListener("submit", async event => {
  if (event.submitter?.value === "cancel") return;
  event.preventDefault();
  const assignment = {
    subject: $("newAssignmentSubject").value.trim(),
    title: $("newAssignmentTitle").value.trim(),
    deadline: Number($("newAssignmentDeadline").value),
    difficulty: Number($("newAssignmentDifficulty").value)
  };
  if (!assignment.subject || !assignment.title || assignment.deadline < 0 ||
      !Number.isInteger(assignment.difficulty) || assignment.difficulty < 1 || assignment.difficulty > 5) {
    showToast("Please enter valid assignment details.");
    return;
  }
  try {
    await apiRequest(`/students/${state.student.sid}/assignments`, {
      method: "POST", body: JSON.stringify(assignment)
    });
    state.assignments = (await apiRequest(`/students/${state.student.sid}/assignments`)).assignments;
    renderAll();
    $("assignmentDialog").close();
    showToast("Assignment saved successfully.");
  } catch (error) { showToast(error.message); }
});
$("assignmentTable").addEventListener("click", async event => {
  const button = event.target.closest(".complete-assignment");
  if (!button) return;
  try {
    await apiRequest(`/students/${state.student.sid}/assignments/${button.dataset.id}`, {
      method: "PATCH", body: JSON.stringify({ status: "Completed" })
    });
    state.assignments = (await apiRequest(`/students/${state.student.sid}/assignments`)).assignments;
    renderAll();
    showToast("Assignment marked completed.");
  } catch (error) { showToast(error.message); }
});
$("processAssignmentBtn").addEventListener("click", async () => {
  if (!pendingAssignments().length) {
    $("queueMessage").textContent = "The assignment queue is empty.";
    return;
  }
  try {
    const result = await apiRequest(`/students/${state.student.sid}/assignments/process-next`, {
      method: "POST", body: JSON.stringify({})
    });
    state.assignments = (await apiRequest(`/students/${state.student.sid}/assignments`)).assignments;
    renderAll();
    $("queueMessage").textContent = `Processed ${result.title} (Priority ${result.priority}).`;
    showToast("Next assignment processed successfully.");
  } catch (error) { showToast(error.message); }
});

/* Study history: persistent stack per student */
$("addHistoryBtn").addEventListener("click", () => {
  $("newHistoryTopic").value = "";
  $("historyDialog").showModal();
});
$("historyModalForm").addEventListener("submit", async event => {
  if (event.submitter?.value === "cancel") return;
  event.preventDefault();
  const topic_name = $("newHistoryTopic").value.trim();
  if (!topic_name) return;
  try {
    await apiRequest(`/students/${state.student.sid}/history`, {
      method: "POST", body: JSON.stringify({ topic_name })
    });
    state.history = (await apiRequest(`/students/${state.student.sid}/history`)).history.map(item => item.topic_name);
    renderAll();
    $("historyDialog").close();
    showToast("Topic pushed onto the study-history stack.");
  } catch (error) { showToast(error.message); }
});
$("popHistoryBtn").addEventListener("click", async () => {
  if (!state.history.length) return showToast("The study-history stack is empty.");
  try {
    await apiRequest(`/students/${state.student.sid}/history`, { method: "DELETE" });
    state.history = (await apiRequest(`/students/${state.student.sid}/history`)).history.map(item => item.topic_name);
    renderAll();
    showToast("Most recent study topic removed.");
  } catch (error) { showToast(error.message); }
});

/* The graph is rendered from the topic nodes and edges returned by the C graph. */
function wrapSvgLabel(value, maxChars = 29) {
  const words = String(value).split(/\s+/);
  const lines = [];
  let line = "";
  words.forEach(word => {
    const candidate = line ? `${line} ${word}` : word;
    if (candidate.length > maxChars && line) {
      lines.push(line);
      line = word;
    } else line = candidate;
  });
  if (line) lines.push(line);
  return lines.slice(0, 2);
}

async function loadTopicGraph() {
  const data = await apiRequest("/topic-graph");
  state.graphNodes = data.nodes || [];
  state.graphEdges = data.edges || [];
  renderTopicGraph();
}

function renderTopicGraph() {
  const host = $("topicGraph");
  if (!host) return;
  const selectedSubject = $("topicSubjectFilter").value;
  const nodes = selectedSubject === "all"
    ? state.graphNodes
    : state.graphNodes.filter(node => node.subject === selectedSubject);
  if (!nodes.length) {
    host.innerHTML = `<p class="muted">No topic dependencies are available for this subject.</p>`;
    return;
  }

  const subjects = [...new Set(nodes.map(node => node.subject))];
  const columnWidth = 300, nodeWidth = 264, nodeHeight = 48;
  const positions = {};
  let maxRows = 0;
  subjects.forEach((subject, column) => {
    const group = nodes.filter(node => node.subject === subject);
    maxRows = Math.max(maxRows, group.length);
    group.forEach((node, index) => {
      positions[node.topic_id] = {
        x: 18 + column * columnWidth,
        y: 34 + index * 66,
        cx: 18 + column * columnWidth + nodeWidth / 2
      };
    });
  });

  const width = Math.max(300, subjects.length * columnWidth);
  const height = Math.max(180, 70 + maxRows * 66);
  const visibleIds = new Set(nodes.map(node => Number(node.topic_id)));
  const edges = state.graphEdges.filter(edge =>
    visibleIds.has(Number(edge.from)) && visibleIds.has(Number(edge.to))
  );

  const edgeMarkup = edges.map(edge => {
    const from = positions[edge.from], to = positions[edge.to];
    if (!from || !to) return "";
    const startY = from.y + nodeHeight;
    const endY = to.y;
    const midY = (startY + endY) / 2;
    return `<path class="graph-edge" d="M ${from.cx} ${startY} C ${from.cx} ${midY}, ${to.cx} ${midY}, ${to.cx} ${endY}" marker-end="url(#graphArrow)"><title>Topic ${edge.from} leads to topic ${edge.to}</title></path>`;
  }).join("");

  const nodeMarkup = nodes.map(node => {
    const pos = positions[node.topic_id];
    const id = Number(node.topic_id);
    const isStart = Number($("traversalStart").value) === id;
    const isVisited = state.visitedTopicIds.includes(id);
    const classes = ["graph-topic-node", isStart ? "is-start" : "", isVisited ? "is-visited" : ""].filter(Boolean).join(" ");
    const labelLines = wrapSvgLabel(node.topic_name);
    const labelMarkup = labelLines.map((line, index) =>
      `<tspan x="${pos.x + nodeWidth / 2}" dy="${index === 0 ? (labelLines.length === 1 ? 5 : -3) : 15}">${escapeHTML(line)}</tspan>`
    ).join("");
    return `<g class="${classes}" data-topic-id="${id}" role="button" tabindex="0" aria-label="Select topic ${id}: ${escapeHTML(node.topic_name)}"><title>${id}. ${escapeHTML(node.topic_name)} — ${escapeHTML(node.subject)}</title><rect x="${pos.x}" y="${pos.y}" width="${nodeWidth}" height="${nodeHeight}" rx="11"></rect><text x="${pos.x + nodeWidth / 2}" y="${pos.y + nodeHeight / 2}" text-anchor="middle">${labelMarkup}</text><text class="graph-node-id" x="${pos.x + 12}" y="${pos.y + 17}">#${id}</text></g>`;
  }).join("");

  host.innerHTML = `<svg class="topic-graph-svg" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}" role="img" aria-label="Topic dependency graph with ${nodes.length} topics and ${edges.length} connections"><defs><marker id="graphArrow" markerWidth="8" markerHeight="8" refX="6" refY="3" orient="auto"><path d="M0,0 L0,6 L6,3 z" class="graph-arrow-head"></path></marker></defs>${edgeMarkup}${nodeMarkup}</svg>`;
  host.querySelectorAll(".graph-topic-node").forEach(nodeElement => {
    const chooseNode = () => {
      $("traversalStart").value = nodeElement.dataset.topicId;
      state.visitedTopicIds = [];
      $("traversalOutput").textContent = `Starting topic selected: ${state.graphNodes.find(item => Number(item.topic_id) === Number(nodeElement.dataset.topicId))?.topic_name || "Topic"}. Run BFS or DFS to explore its connected topics.`;
      renderTopicGraph();
    };
    nodeElement.addEventListener("click", chooseNode);
    nodeElement.addEventListener("keydown", event => {
      if (event.key === "Enter" || event.key === " ") {
        event.preventDefault();
        chooseNode();
      }
    });
  });
  $("graphCaption").textContent = `${nodes.length} topics · ${edges.length} dependency connections · Select any node or change the starting topic ID.`;
}

/* Topic progress: each student has an independent completion record */
$("markTopicBtn").addEventListener("click", () => {
  renderTopics();
  if (!$("completedTopicName").options.length || $("completedTopicName").options.length === 1) {
    showToast("All topics are already marked complete.");
    return;
  }
  $("topicDialog").showModal();
});
$("topicModalForm").addEventListener("submit", async event => {
  if (event.submitter?.value === "cancel") return;
  event.preventDefault();
  const topicId = Number($("completedTopicName").value);
  if (!topicId) return showToast("Please select a topic.");
  try {
    await apiRequest(`/students/${state.student.sid}/topics/${topicId}`, {
      method: "PUT", body: JSON.stringify({ status: 1 })
    });
    state.topics = (await apiRequest(`/students/${state.student.sid}/topics`)).topics;
    renderAll();
    $("topicDialog").close();
    showToast("Topic progress saved for this student.");
  } catch (error) { showToast(error.message); }
});
$("topicSubjectFilter").addEventListener("change", () => {
  const subject = $("topicSubjectFilter").value;
  if (subject !== "all") {
    const subjectNodes = state.graphNodes.filter(node => node.subject === subject);
    const currentStart = Number($("traversalStart").value);
    if (subjectNodes.length && !subjectNodes.some(node => Number(node.topic_id) === currentStart)) {
      $("traversalStart").value = subjectNodes[0].topic_id;
      state.visitedTopicIds = [];
      $("traversalOutput").textContent = `Starting topic changed to ${subjectNodes[0].topic_name} for the selected subject.`;
    }
  }
  renderTopics();
  renderTopicGraph();
});
$("traversalStart").addEventListener("input", () => {
  state.visitedTopicIds = [];
  renderTopicGraph();
});

/* BFS and DFS are executed by the compiled C program through Flask. */
async function runTraversal(kind) {
  const start_topic_id = Number($("traversalStart").value);
  if (!Number.isInteger(start_topic_id) || start_topic_id < 1 || start_topic_id > 36) {
    $("traversalOutput").textContent = "Enter a starting topic ID from 1 to 36.";
    return;
  }
  $("traversalOutput").textContent = `Running ${kind.toUpperCase()} traversal...`;
  try {
    const data = await apiRequest(`/topics/${kind}`, {
      method: "POST", body: JSON.stringify({ start_topic_id })
    });
    const visitedNames = data.traversal || [];
    state.visitedTopicIds = visitedNames.map(name =>
      Number(state.graphNodes.find(node => node.topic_name === name)?.topic_id)
    ).filter(Number.isFinite);
    const traversalDetails = visitedNames.map(name => {
      const topic = state.graphNodes.find(node => node.topic_name === name);
      return topic ? `${topic.topic_id}. ${topic.topic_name}` : name;
    });
    $("traversalOutput").textContent = `${data.algorithm} · ${visitedNames.length} topic(s) visited: ${traversalDetails.join(" → ")}`;
    renderTopicGraph();
  } catch (error) {
    $("traversalOutput").textContent = error.message;
  }
}
$("runBfsBtn").addEventListener("click", () => runTraversal("bfs"));
$("runDfsBtn").addEventListener("click", () => runTraversal("dfs"));

async function runTopicQuery(kind) {
  const topicId = Number($("traversalStart").value);
  if (!Number.isInteger(topicId) || topicId < 1 || topicId > 36) {
    $("traversalOutput").textContent = "Enter a topic ID from 1 to 36.";
    return;
  }
  const output = $("traversalOutput");
  output.textContent = kind === "prerequisites" ? "Checking topic prerequisites..." : "Finding suggested next topics...";
  try {
    const data = await apiRequest(`/students/${state.student.sid}/topics/${topicId}/${kind}`);
    const topicName = state.topics.find(topic => Number(topic.topic_id) === topicId)?.topic_name || `Topic ${topicId}`;
    if (kind === "prerequisites") {
      const items = (data.prerequisites || []).map(item => {
        const topic = state.topics.find(entry => Number(entry.topic_id) === item.topic_id);
        return `${topic?.topic_name || `Topic ${item.topic_id}`} — ${item.completed ? "Completed" : "Study this first"}`;
      });
      output.textContent = items.length ? `Prerequisites for ${topicName}: ${items.join(" | ")}` : `${topicName} has no listed prerequisites.`;
    } else {
      const items = (data.next_topics || []).map(id => state.topics.find(topic => Number(topic.topic_id) === id)?.topic_name || `Topic ${id}`);
      output.textContent = items.length ? `Suggested topics after ${topicName}: ${items.join(" → ")}` : `No incomplete next topic is available after ${topicName}.`;
    }
  } catch (error) { output.textContent = error.message; }
}
$("checkPrereqBtn").addEventListener("click", () => runTopicQuery("prerequisites"));
$("suggestNextBtn").addEventListener("click", () => runTopicQuery("next"));

/* Profile menu */
$("profileMenuBtn").addEventListener("click", event => {
  event.stopPropagation();
  $("profileDropdown").classList.toggle("show");
});
$("viewProfileBtn").addEventListener("click", () => {
  $("profileDropdown").classList.remove("show");
  goTo("student");
});
$("aboutProjectBtn").addEventListener("click", () => {
  $("profileDropdown").classList.remove("show");
  showToast("Smart Student Academic Assistant helps students manage academic activities and track progress.");
});
document.addEventListener("click", event => {
  if (!event.target.closest(".profile-mini")) $("profileDropdown").classList.remove("show");
});

$("refreshStudentsBtn").addEventListener("click", async () => {
  const currentId = state.student?.sid;
  try {
    const data = await apiRequest("/students");
    state.students = data.students || [];
    $("studentSelect").innerHTML = state.students.map(student =>
      `<option value="${student.sid}">${escapeHTML(student.name)} · ${student.sid}</option>`
    ).join("");
    const selected = state.students.find(student => String(student.sid) === String(currentId)) || state.students[0];
    if (selected) await loadStudent(selected.sid);
    showToast(`Student list refreshed. ${state.students.length} record(s) available.`);
  } catch (error) { showToast(`Could not refresh students: ${error.message}`); }
});

async function initializeApp() {
  try {
    await fetchStudents();
    await loadTopicGraph();
    console.log(`Loaded ${state.students.length} student records and ${state.graphNodes.length} graph topics.`);
  } catch (error) {
    console.error("Application initialization error:", error);
    showToast(`Unable to load the application: ${error.message}`);
  }
}

initializeApp();
