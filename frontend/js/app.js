
// ==========================================
// CAMPUSHUB - FRONTEND APPLICATION
// ==========================================

// Backend API address
const API_BASE_URL = "http://localhost:8080/api";

const page = document.body.dataset.page;

// ==========================================
// DEMO DATA
// ==========================================

const defaultData = {
    profile: {
        name: "Rahul Patil",
        prn: "CAMPUS001",
        email: "rahul.test@example.com",
        department: "Computer Science",
        year: "2024",
        semester: "5"
    },

    marks: [
        { subject: "Data Structures", code: "CS501", marks: 82, total: 100 },
        { subject: "Database Management", code: "CS502", marks: 76, total: 100 },
        { subject: "Artificial Intelligence", code: "CS503", marks: 85, total: 100 },
        { subject: "Computer Networks", code: "CS504", marks: 69, total: 100 }
    ],

    attendance: [
        { subject: "Data Structures", attended: 32, total: 36 },
        { subject: "Database Management", attended: 28, total: 35 },
        { subject: "Artificial Intelligence", attended: 30, total: 32 },
        { subject: "Computer Networks", attended: 25, total: 30 }
    ],

    projects: [
        {
            name: "Student Management System",
            tech: "C++, MySQL",
            description: "A college student record management system."
        },
        {
            name: "Portfolio Website",
            tech: "HTML, CSS, JavaScript",
            description: "A personal portfolio website."
        }
    ],

    activities: [
        {
            title: "College Hackathon",
            type: "Technical",
            description: "Participated in a college-level hackathon."
        }
    ],

    faculty: [
        {
            name: "Dr. Amit Sharma",
            department: "Computer Science",
            email: "amit@example.com"
        },
        {
            name: "Prof. Sneha Patil",
            department: "Information Technology",
            email: "sneha@example.com"
        },
        {
            name: "Prof. Rajesh Kulkarni",
            department: "Artificial Intelligence",
            email: "rajesh@example.com"
        }
    ]
};

// ==========================================
// LOAD AND SAVE DATA
// ==========================================

let data;

try {
    data = JSON.parse(localStorage.getItem("campushubData")) || defaultData;
} catch {
    data = defaultData;
}

let academicRecords = [];
let attendanceRecords = [];

function saveData() {
    localStorage.setItem("campushubData", JSON.stringify(data));
}

// ==========================================
// AUTHENTICATION
// ==========================================

function getToken() {
    return sessionStorage.getItem("campushubToken");
}

function logout() {
    sessionStorage.removeItem("campushubToken");
    sessionStorage.removeItem("campushubUser");

    window.location.href = "login.html";
}

// ==========================================
// HTML SECURITY HELPER
// ==========================================

function escapeHTML(value) {
    return String(value).replace(/[&<>"']/g, character => ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#39;"
    })[character]);
}

// ==========================================
// LOGIN PAGE
// ==========================================

async function handleLogin(event) {
    event.preventDefault();

    const form = event.target;
    const email = form.elements.email.value.trim();
    const password = form.elements.password.value;

    const message = document.getElementById("loginMessage");
    const button = document.getElementById("loginButton");

    message.textContent = "";
    button.disabled = true;
    button.textContent = "Signing in...";

    try {
        const response = await fetch(`${API_BASE_URL}/login`, {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify({
                email: email,
                password: password
            })
        });

        const result = await response.json();

        if (!response.ok || result.status !== "success" || !result.token) {
            throw new Error(result.message || "Login failed.");
        }

        // Store JWT for this browser session
        sessionStorage.setItem("campushubToken", result.token);

        sessionStorage.setItem(
            "campushubUser",
            JSON.stringify({
                user_id: result.user_id,
                role: result.role
            })
        );

        // Clear password field
        form.reset();

        // Redirect after successful login
        window.location.href = "dashboard.html";

    } catch (error) {
        message.textContent =
            error.message === "Failed to fetch"
                ? "Cannot connect to CampusHub server. Check that the backend is running and browser access is allowed."
                : error.message;

        button.disabled = false;
        button.textContent = "Sign In";
    }
}

// ==========================================
// NAVIGATION
// ==========================================

const navigation = [
    ["Dashboard", "dashboard"],
    ["My Profile", "profile"],
    ["Academics", "academics"],
    ["Attendance", "attendance"],
    ["Projects", "projects"],
    ["Activities", "activities"],
    ["Faculty", "faculty"]
];

function layout(title, subtitle, content) {
    return `
        <aside class="sidebar">

            <div class="logo">
                Campus<span>Hub</span>
            </div>

            ${navigation.map(([name, key]) => `
                <a
                    class="nav-link ${page === key ? "active" : ""}"
                    href="${key}.html"
                >
                    ${name}
                </a>
            `).join("")}

            <button
                class="primary-btn"
                id="logoutButton"
                type="button"
            >
                Logout
            </button>

        </aside>

        <main class="main">

            <header class="topbar">

                <div>
                    <h1>${title}</h1>
                    <p class="subtitle">${subtitle}</p>
                </div>

                <div class="profile-chip">
                    ${escapeHTML(data.profile.name)}
                </div>

            </header>

            ${content}

        </main>
    `;
}

// ==========================================
// DASHBOARD
// ==========================================

function dashboardPage() {

    // Calculate weighted average from database marks
    const totalMarks = academicRecords.reduce(
        (sum, item) => sum + Number(item.total_marks || 0), 0
    );

    const obtainedMarks = academicRecords.reduce(
        (sum, item) => sum + Number(item.marks_obtained || 0), 0
    );

    const average = totalMarks
        ? Math.round(obtainedMarks / totalMarks * 100)
        : 0;

    // Calculate overall attendance from database records
    const presentCount = attendanceRecords.filter(
        item => item.status === "Present"
    ).length;

    const attendance = attendanceRecords.length
        ? Math.round(presentCount / attendanceRecords.length * 100)
        : 0;

    return layout(
        "Dashboard",
        "Your college activity at a glance.",
        `
        <section class="stats">
            <div class="card">
                <div class="stat-label">Attendance</div>
                <div class="stat-value">${attendance}%</div>
            </div>
            <div class="card">
                <div class="stat-label">Average Marks</div>
                <div class="stat-value">${average}%</div>
            </div>
            <div class="card">
                <div class="stat-label">Projects</div>
                <div class="stat-value">${projectRecords.length}</div>
            </div>
            <div class="card">
                <div class="stat-label">Activities</div>
                <div class="stat-value">${activityRecords.length}</div>
            </div>
        </section>

        <section class="card">
            <h2 class="section-title">Student Overview</h2>
            <p><b>Name:</b> ${escapeHTML(data.profile.name)}</p>
            <p><b>PRN:</b> ${escapeHTML(data.profile.prn)}</p>
            <p><b>Department:</b> ${escapeHTML(data.profile.department)}</p>
            <p><b>Semester:</b> ${escapeHTML(data.profile.semester)}</p>
        </section>

        <section class="card">
            <h2 class="section-title">Quick Links</h2>
            <a class="primary-btn" href="academics.html">
                View Academics
            </a>
            <a class="primary-btn" href="attendance.html">
                View Attendance
            </a>
        </section>
        `
    );
}
// ==========================================
// PROFILE
// ==========================================

function profilePage() {
    return layout(
        "My Profile",
        "Manage your student information.",
        `
        <section class="card">
            <h2 class="section-title">Personal Information</h2>
            <form id="profileForm">
                <label>Full Name</label>
                <input class="form-control" name="full_name"
                    value="${escapeHTML(data.profile.name)}" required maxlength="120">

                <label>PRN</label>
                <input class="form-control"
                    value="${escapeHTML(data.profile.prn)}" disabled>

                <label>Email</label>
                <input class="form-control" type="email"
                    value="${escapeHTML(data.profile.email)}" disabled>

                <label>Phone</label>
                <input class="form-control" name="phone" type="tel"
                    value="${escapeHTML(data.profile.phone || "")}" maxlength="20">

                <label>Department</label>
                <input class="form-control"
                    value="${escapeHTML(data.profile.department)}" disabled>

                <label>Admission Year</label>
                <input class="form-control" name="admission_year" type="number"
                    min="2000" max="2100"
                    value="${escapeHTML(data.profile.year)}">

                <label>Semester</label>
                <input class="form-control" name="current_semester" type="number"
                    min="1" max="12"
                    value="${escapeHTML(data.profile.semester)}">

                <button class="primary-btn" type="submit">Save Changes</button>
            </form>
        </section>
        `
    );
}

// ==========================================

function academicsPage() {
    const rows = academicRecords.length
        ? academicRecords.map(item => `
            <tr>
                <td>${escapeHTML(item.subject_name)}</td>
                <td>${escapeHTML(item.subject_code)}</td>
                <td>${item.semester}</td>
                <td>${escapeHTML(item.exam_type)}</td>
                <td>${item.marks_obtained}/${item.total_marks}</td>
                <td>${escapeHTML(item.exam_date || "Not available")}</td>
            </tr>
        `).join("")
        : `<tr><td colspan="6">No academic records have been added yet.</td></tr>`;

    return layout(
        "Academics",
        "Your examination performance.",
        `
        <section class="card">
            <h2 class="section-title">Semester Marks</h2>
            <table>
                <thead>
                    <tr>
                        <th>Subject</th>
                        <th>Code</th>
                        <th>Semester</th>
                        <th>Exam</th>
                        <th>Marks</th>
                        <th>Exam Date</th>
                    </tr>
                </thead>
                <tbody>${rows}</tbody>
            </table>
        </section>
        `
    );
}


// ==========================================

// ATTENDANCE
// ==========================================

function attendancePage() {
    const grouped = {};

    attendanceRecords.forEach(item => {
        const key = item.subject_code;

        if (!grouped[key]) {
            grouped[key] = {
                subject: item.subject_name,
                code: item.subject_code,
                semester: item.semester,
                present: 0,
                total: 0
            };
        }

        grouped[key].total++;

        if (item.status === "Present") {
            grouped[key].present++;
        }
    });

    const records = Object.values(grouped);

    const rows = records.map(item => {
        const percentage = Math.round(
            item.present / item.total * 100
        );

        return `
            <div style="margin-bottom:24px">
                <b>${escapeHTML(item.subject)}</b>
                <p class="subtitle">
                    ${item.present}/${item.total} classes attended
                    — ${percentage}%
                </p>
                <div style="
                    height:10px;
                    background:#e8ebf2;
                    border-radius:10px;
                    overflow:hidden;
                ">
                    <div style="
                        height:100%;
                        width:${percentage}%;
                        background:#3157d5;
                        border-radius:10px;
                    "></div>
                </div>
            </div>
        `;
    }).join("");

    const presentCount = attendanceRecords.filter(
        item => item.status === "Present"
    ).length;

    const totalCount = attendanceRecords.length;

    const overall = totalCount
        ? Math.round(presentCount / totalCount * 100)
        : 0;

    return layout(
        "Attendance",
        "Monitor your class attendance.",
        `
        <section class="card">
            <h2 class="section-title">Overall Attendance</h2>
            <h1>${totalCount ? overall + "%" : "No records"}</h1>
            <p class="subtitle">
                ${presentCount} present out of ${totalCount} recorded classes
            </p>
        </section>

        <section class="card">
            <h2 class="section-title">Subject-wise Attendance</h2>
            ${records.length ? rows : `
                <p class="subtitle">
                    No attendance records have been added yet.
                </p>
            `}
        </section>
        `
    );
}

// ==========================================
// PROJECTS
// ==========================================


let projectRecords = [];

function projectsPage() {
    return layout(
        "My Projects",
        "Manage your technical portfolio.",
        `
        <section class="card">
            <h2 class="section-title">Add New Project</h2>
            <form id="projectForm">
                <label>Project Name</label>
                <input class="form-control" name="project_name" maxlength="150" required>

                <label>Technologies</label>
                <input class="form-control" name="technologies" maxlength="255" required>

                <label>Description</label>
                <textarea class="form-control" name="description" required></textarea>

                <label>GitHub Link (optional)</label>
                <input class="form-control" name="github_link" type="url">

                <label>Project Link (optional)</label>
                <input class="form-control" name="project_link" type="url">

                <button class="primary-btn" type="submit">Add Project</button>
            </form>
        </section>

        <section class="card">
            <h2 class="section-title">My Projects</h2>
            ${
                projectRecords.length
                ? projectRecords.map(item => `
                    <div style="margin-bottom:20px">
                        <h3>${escapeHTML(item.project_name || "")}</h3>
                        <p class="subtitle">${escapeHTML(item.technologies || "")}</p>
                        <p>${escapeHTML(item.description || "")}</p>
                        ${item.github_link ? `<p><a href="${escapeHTML(item.github_link)}" target="_blank" rel="noopener noreferrer">GitHub</a></p>` : ""}
                        ${item.project_link ? `<p><a href="${escapeHTML(item.project_link)}" target="_blank" rel="noopener noreferrer">Project Link</a></p>` : ""}
                    </div>
                `).join("")
                : "<p>No projects added yet.</p>"
            }
        </section>
        `
    );
}

// ACTIVITIES
// ==========================================


let activityRecords = [];

function activitiesPage() {
    return layout(
        "Activities",
        "Showcase your achievements.",
        `
        <section class="card">
            <h2 class="section-title">Add Activity</h2>
            <form id="activityForm">
                <label>Activity Title</label>
                <input class="form-control" name="title" maxlength="150" required>

                <label>Activity Type</label>
                <select class="form-control" name="type">
                    <option>Technical</option>
                    <option>Sports</option>
                    <option>Cultural</option>
                    <option>Other</option>
                </select>

                <label>Description</label>
                <textarea class="form-control" name="description" required></textarea>

                <button class="primary-btn" type="submit">Add Activity</button>
            </form>
        </section>

        <section class="card">
            <h2 class="section-title">My Activities</h2>
            ${
                activityRecords.length
                ? activityRecords.map(item => `
                    <div style="margin-bottom:20px">
                        <h3>${escapeHTML(item.title || "")}</h3>
                        <span class="badge">${escapeHTML(item.type || "")}</span>
                        <p>${escapeHTML(item.description || "")}</p>
                    </div>
                `).join("")
                : "<p>No activities added yet.</p>"
            }
        </section>
        `
    );
}

// FACULTY
// ==========================================

function facultyPage() {
    return layout(
        "Faculty Directory",
        "Connect with your faculty members.",
        `
        <section class="card">

            <h2 class="section-title">Faculty Members</h2>

            <table>

                <thead>
                    <tr>
                        <th>Name</th>
                        <th>Department</th>
                        <th>Email</th>
                    </tr>
                </thead>

                <tbody>
                    ${data.faculty.map(item => `
                        <tr>
                            <td>${escapeHTML(item.name)}</td>
                            <td>${escapeHTML(item.department)}</td>
                            <td>${escapeHTML(item.email)}</td>
                        </tr>
                    `).join("")}
                </tbody>

            </table>

        </section>
        `
    );
}

// ==========================================
// PAGE RENDERING
// ==========================================


// ==========================================
// PAGE RENDERING
// ==========================================

const pages = {
    dashboard: dashboardPage,
    profile: profilePage,
    academics: academicsPage,
    attendance: attendancePage,
    projects: projectsPage,
    activities: activitiesPage,
    faculty: facultyPage
};

// ==========================================
// LOAD REAL STUDENT DATA FROM MYSQL
// ==========================================

async function loadAuthenticatedStudent() {
    const token = getToken();

    if (!token) {
        window.location.href = "login.html";
        return false;
    }

    const response = await fetch(`${API_BASE_URL}/students`, {
        method: "GET",
        headers: {
            "Authorization": `Bearer ${token}`
        }
    });

    const result = await response.json();

    if (response.status === 401) {
        logout();
        return false;
    }

    if (!response.ok ||
        result.status !== "success" ||
        !Array.isArray(result.data)) {
        throw new Error(
            result.message || "Could not load student information."
        );
    }

    const savedUser = JSON.parse(
        sessionStorage.getItem("campushubUser") || "{}"
    );

    const student = result.data.find(
        item => Number(item.user_id) === Number(savedUser.user_id)
    );

    if (!student) {
        throw new Error(
            "No student profile is linked to this login account."
        );
    }

    // Update profile using actual database information.
    data.profile = {
        name: student.full_name || "Student",
        prn: student.prn || "",
        email: savedUser.email || "",
        department: student.department_id
            ? `Department ${student.department_id}`
            : "Not assigned",
        year: student.admission_year
            ? String(student.admission_year)
            : "",
        semester: student.current_semester
            ? String(student.current_semester)
            : ""
    };

    saveData();

    return true;
}

// ==========================================
// INITIALIZE APPLICATION
// ==========================================

async function loadAcademicRecords() {
    const token = getToken();

    const response = await fetch(`${API_BASE_URL}/academics`, {
        method: "GET",
        headers: {
            "Authorization": `Bearer ${token}`
        }
    });

    const result = await response.json();

    if (response.status === 401) {
        logout();
        return false;
    }

    if (!response.ok || result.status !== "success" ||
        !Array.isArray(result.data)) {
        throw new Error(result.message || "Could not load academic records.");
    }

    academicRecords = result.data;
    return true;
}


async function loadAttendanceRecords() {
    const token = getToken();

    const response = await fetch(`${API_BASE_URL}/attendance`, {
        method: "GET",
        headers: {
            "Authorization": `Bearer ${token}`
        }
    });

    const result = await response.json();

    if (response.status === 401) {
        logout();
        return false;
    }

    if (!response.ok || result.status !== "success" ||
        !Array.isArray(result.data)) {
        throw new Error(
            result.message || "Could not load attendance records."
        );
    }

    attendanceRecords = result.data;
    return true;
}



async function loadProjectRecords() {
    const response = await fetch(`${API_BASE_URL}/projects`, {
        headers: { "Authorization": `Bearer ${getToken()}` }
    });

    const result = await response.json();

    if (response.status === 401) {
        logout();
        return false;
    }

    if (!response.ok || result.status !== "success" ||
        !Array.isArray(result.data)) {
        throw new Error(result.message || "Could not load projects.");
    }

    projectRecords = result.data;
    return true;
}

async function submitProjectForm(form) {
    const button = form.querySelector('button[type="submit"]');
    button.disabled = true;
    button.textContent = "Saving...";

    try {
        const response = await fetch(`${API_BASE_URL}/projects`, {
            method: "POST",
            headers: {
                "Content-Type": "application/json",
                "Authorization": `Bearer ${getToken()}`
            },
            body: JSON.stringify(Object.fromEntries(new FormData(form)))
        });

        const result = await response.json();

        if (response.status === 401) {
            logout();
            return;
        }

        if (!response.ok || result.status !== "success") {
            throw new Error(result.message || "Could not save project.");
        }

        alert("Project saved successfully!");
        await loadProjectRecords();
        document.body.innerHTML = pages[page]();

    } catch (error) {
        alert(error.message);
        button.disabled = false;
        button.textContent = "Add Project";
    }
}


async function loadActivityRecords() {
    const response = await fetch(`${API_BASE_URL}/activities`, {
        headers: {
            "Authorization": `Bearer ${getToken()}`
        }
    });

    const result = await response.json();

    if (response.status === 401) {
        logout();
        return false;
    }

    if (!response.ok || result.status !== "success" ||
        !Array.isArray(result.data)) {
        throw new Error(result.message || "Could not load activities.");
    }

    activityRecords = result.data;
    return true;
}

async function submitActivityForm(form) {
    const button = form.querySelector('button[type="submit"]');
    button.disabled = true;
    button.textContent = "Saving...";

    try {
        const response = await fetch(`${API_BASE_URL}/activities`, {
            method: "POST",
            headers: {
                "Content-Type": "application/json",
                "Authorization": `Bearer ${getToken()}`
            },
            body: JSON.stringify(Object.fromEntries(new FormData(form)))
        });

        const result = await response.json();

        if (response.status === 401) {
            logout();
            return;
        }

        if (!response.ok || result.status !== "success") {
            throw new Error(result.message || "Could not save activity.");
        }

        alert("Activity saved successfully!");
        await loadActivityRecords();
        document.body.innerHTML = pages[page]();

    } catch (error) {
        alert(error.message);
        button.disabled = false;
        button.textContent = "Add Activity";
    }
}

async function loadProfileRecord() {
    const response = await fetch(`${API_BASE_URL}/profile`, {
        headers: {
            "Authorization": `Bearer ${getToken()}`
        }
    });

    const result = await response.json();

    if (response.status === 401) {
        logout();
        return false;
    }

    if (!response.ok || result.status !== "success" || !result.data) {
        throw new Error(result.message || "Could not load profile.");
    }

    const student = result.data;

    data.profile = {
        name: student.full_name || "",
        prn: student.prn || "",
        email: student.email || "",
        phone: student.phone || "",
        department: student.department_id
            ? `Department ${student.department_id}`
            : "Not assigned",
        year: student.admission_year
            ? String(student.admission_year)
            : "",
        semester: student.current_semester
            ? String(student.current_semester)
            : ""
    };

    return true;
}

async function submitProfileForm(form) {
    const button = form.querySelector('button[type="submit"]');
    if (button) {
        button.disabled = true;
        button.textContent = "Saving...";
    }

    try {
        const values = Object.fromEntries(new FormData(form));

        const payload = {
            full_name: values.full_name.trim(),
            phone: (values.phone || "").trim(),
            admission_year: Number(values.admission_year || 0),
            current_semester: Number(values.current_semester || 0)
        };

        const response = await fetch(`${API_BASE_URL}/profile`, {
            method: "PUT",
            headers: {
                "Content-Type": "application/json",
                "Authorization": `Bearer ${getToken()}`
            },
            body: JSON.stringify(payload)
        });

        const result = await response.json();

        if (response.status === 401) {
            logout();
            return;
        }

        if (!response.ok || result.status !== "success") {
            throw new Error(result.message || "Could not update profile.");
        }

        alert("Profile updated successfully!");
        window.location.reload();

    } catch (error) {
        alert(error.message);
        if (button) {
            button.disabled = false;
            button.textContent = "Save Changes";
        }
    }
}

async function initializePage() {

    // Login page
    if (page === "login") {

        if (getToken()) {
            window.location.href = "dashboard.html";
        } else {
            document
                .getElementById("loginForm")
                ?.addEventListener("submit", handleLogin);
        }

        return;
    }

    // Ignore unknown pages
    if (!pages[page]) {
        return;
    }

    try {

        // Fetch authenticated student's database record
        const loaded = await loadAuthenticatedStudent();

        if (loaded && page === "dashboard") {
            const academicsLoaded = await loadAcademicRecords();
            if (!academicsLoaded) return;

            const attendanceLoaded = await loadAttendanceRecords();
            if (!attendanceLoaded) return;

            const projectsLoaded = await loadProjectRecords();
            if (!projectsLoaded) return;

            const activitiesLoaded = await loadActivityRecords();
            if (!activitiesLoaded) return;
        }

        if (loaded && page === "profile") {
            const profileLoaded = await loadProfileRecord();
            if (!profileLoaded) return;
        }
        if (loaded && page === "academics") {
            const academicsLoaded = await loadAcademicRecords();

            if (!academicsLoaded) return;
        }

        if (loaded && page === "attendance") {
            const attendanceLoaded = await loadAttendanceRecords();

            if (!attendanceLoaded) return;
        }

        if (loaded && page === "projects") {
            const projectsLoaded = await loadProjectRecords();
            if (!projectsLoaded) return;
        }

        if (loaded && page === "activities") {
            const activitiesLoaded = await loadActivityRecords();
            if (!activitiesLoaded) return;
        }

        if (loaded) {
            document.body.innerHTML = pages[page]();
        }

    } catch (error) {

        document.body.innerHTML = `
            <main class="main">
                <section class="card">

                    <h2>Unable to load your dashboard</h2>

                    <p>${escapeHTML(error.message)}</p>

                    <button
                        class="primary-btn"
                        type="button"
                        onclick="window.location.reload()">
                        Try Again
                    </button>

                    <button
                        class="primary-btn"
                        type="button"
                        onclick="sessionStorage.clear();
                        window.location.href='login.html'">
                        Sign Out
                    </button>

                </section>
            </main>
        `;
    }
}

initializePage();

// ==========================================
// FORM HANDLING
// ==========================================

document.addEventListener("submit", event => {

    const form = event.target;

    if (
        form.id === "loginForm" ||
        !pages[page] ||
        !getToken()
    ) {
        return;
    }

    event.preventDefault();

    if (form.id === "projectForm") {
        event.preventDefault();
        submitProjectForm(form);
        return;
    }

    if (form.id === "activityForm") {
        submitActivityForm(form);
        return;
    }

    if (form.id === "profileForm") {
        submitProfileForm(form);
        return;
    }

    const values = Object.fromEntries(
        new FormData(form)
    );

    if (form.id === "profileForm") {
        Object.assign(data.profile, values);
    }

    if (form.id === "projectForm") {
        data.projects.push(values);
    }

    if (form.id === "activityForm") {
        data.activities.push(values);
    }

    saveData();

    window.location.reload();
});

// ==========================================
// BUTTON HANDLING
// ==========================================

document.addEventListener("click", event => {

    // Logout
    if (event.target.closest("#logoutButton")) {
        logout();
        return;
    }

    const projectIndex = event.target.dataset.deleteProject;
    const activityIndex = event.target.dataset.deleteActivity;

    // Delete project
    if (projectIndex !== undefined && getToken()) {

        data.projects.splice(Number(projectIndex), 1);

        saveData();

        window.location.reload();
    }

    // Delete activity
    if (activityIndex !== undefined && getToken()) {

        data.activities.splice(Number(activityIndex), 1);

        saveData();

        window.location.reload();
    }
});
