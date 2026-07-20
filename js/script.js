import { database, ref, get, onValue } from './firebase.js';

const state = {
    students: {},         
    attendanceMap: {},    
    activeSessions: [],   
    computedGrid: [],     
    filteredGrid: [],     
    departments: new Set(),
    years: new Set(),
    pagination: {
        currentPage: 1,
        pageSize: 20
    },
    sorting: {
        column: 'uid',
        direction: 'asc'
    },
    activeFilters: {
        date: '',
        department: 'All',
        year: 'All',
        searchQuery: ''
    }
};

const elements = {
    filterDate: document.getElementById('filter-date'),
    filterDept: document.getElementById('filter-dept'),
    filterYear: document.getElementById('filter-year'),
    searchBox: document.getElementById('search-box'),
    tableBody: document.getElementById('table-body'),
    emptyState: document.getElementById('empty-state'),
    errorPanel: document.getElementById('error-panel'),
    loadingSpinner: document.getElementById('loading-spinner'),
    statsPanel: document.getElementById('session-stats-panel'),
    tableHeaderRow: document.getElementById('table-header-row'),
    btnPrev: document.getElementById('btn-prev'),
    btnNext: document.getElementById('btn-next'),
    pageCurrent: document.getElementById('page-current'),
    pageStart: document.getElementById('page-start'),
    pageEnd: document.getElementById('page-end'),
    totalRows: document.getElementById('total-rows'),
    tableHeaders: [] 
};

document.addEventListener('DOMContentLoaded', async () => {
    setDefaultDate();
    initEventListeners();
    showLoading(true);
    
    try {
        await fetchStudentsConfig();
        setupAttendanceRealtimeListener();
        setupPolledRefreshInterval();
    } catch (error) {
        console.error("Initialization failure: ", error);
        showErrorPanel(true);
        showLoading(false);
    }
});

function setDefaultDate() {
    const today = new Date();
    const yyyy = today.getFullYear();
    const mm = String(today.getMonth() + 1).padStart(2, '0');
    const dd = String(today.getDate()).padStart(2, '0');
    state.activeFilters.date = `${yyyy}-${mm}-${dd}`;
    elements.filterDate.value = state.activeFilters.date;
}

async function fetchStudentsConfig() {
    const studentsRef = ref(database, 'System_Config/Students');
    const snapshot = await get(studentsRef);
    if (snapshot.exists()) {
        state.students = snapshot.val();
        
        state.departments.clear();
        state.years.clear();
        
        Object.values(state.students).forEach(student => {
            if (student.department) state.departments.add(student.department);
            if (student.year) state.years.add(student.year);
        });
        
        populateDropdownFilters();
    }
}

function populateDropdownFilters() {
    elements.filterDept.innerHTML = '<option value="All">All</option>';
    Array.from(state.departments).sort().forEach(dept => {
        const opt = document.createElement('option');
        opt.value = dept;
        opt.textContent = dept;
        elements.filterDept.appendChild(opt);
    });

    elements.filterYear.innerHTML = '<option value="All">All</option>';
    Array.from(state.years).sort().forEach(yr => {
        const opt = document.createElement('option');
        opt.value = yr;
        opt.textContent = yr;
        elements.filterYear.appendChild(opt);
    });
}

function setupAttendanceRealtimeListener() {
    if (!state.activeFilters.date) return;
    const attendanceDateRef = ref(database, `Attendance/${state.activeFilters.date}`);
    
    onValue(attendanceDateRef, (snapshot) => {
        parseAttendanceSnapshot(snapshot.exists(), snapshot.val());
        showErrorPanel(false);
        showLoading(false);
    }, (error) => {
        console.error("Firebase realtime sync execution error: ", error);
        showErrorPanel(true);
        showLoading(false);
    });
}

function setupPolledRefreshInterval() {
    setInterval(async () => {
        if (!state.activeFilters.date) return;
        try {
            const attendanceDateRef = ref(database, `Attendance/${state.activeFilters.date}`);
            const snapshot = await get(attendanceDateRef);
            parseAttendanceSnapshot(snapshot.exists(), snapshot.val());
        } catch (e) {
            console.warn("Background refresh sequence anomaly: ", e);
        }
    }, 5000);
}

function parseAttendanceSnapshot(exists, rawData) {
    state.attendanceMap = {};
    
    // Always consider the 4 fixed layout sessions for UI tracking
    state.activeSessions = ['Morning_Lecture', 'Morning_Break', 'Afternoon_Lect', 'Afternoon_Break'];

    if (exists && rawData) {
        state.activeSessions.forEach(sessionKey => {
            if (rawData[sessionKey] && typeof rawData[sessionKey] === 'object') {
                state.attendanceMap[sessionKey] = rawData[sessionKey];
            }
        });
    }

    renderDynamicLayoutStructure();
    computeGridTransformation();
}

function renderDynamicLayoutStructure() {
    elements.statsPanel.innerHTML = '';
    state.activeSessions.forEach(session => {
        const cleanName = session.replace(/_/g, ' ');
        const hasSessionData = state.attendanceMap[session] !== undefined;
        
        // If data exists, show metrics. If not, fallback to '---' values
        const totalText = hasSessionData ? '0' : '---';
        const presentText = hasSessionData ? '0' : '---';
        const absentText = hasSessionData ? '0' : '---';
        const percentText = hasSessionData ? '0%' : '---';

        const statColumnHtml = `
            <div class="session-stat-column" id="panel-${session}">
                <h3>${escapeHtml(cleanName)}</h3>
                <div class="session-metrics">
                    <div class="metric-item">Total: <span id="total-${session}" class="metric-val">${totalText}</span></div>
                    <div class="metric-item">Present: <span id="present-${session}" class="metric-val text-present">${presentText}</span></div>
                    <div class="metric-item">Absent: <span id="absent-${session}" class="metric-val text-absent">${absentText}</span></div>
                    <div class="metric-item">Rate: <span id="percent-${session}" class="metric-val text-purple">${percentText}</span></div>
                </div>
            </div>
        `;
        elements.statsPanel.insertAdjacentHTML('beforeend', statColumnHtml);
    });

    elements.tableHeaderRow.innerHTML = `
        <th data-sort="uid" class="sortable" style="width: 15%;">UID <span class="sort-icon"></span></th>
        <th data-sort="rollNumber" class="sortable" style="width: 15%;">Roll Number <span class="sort-icon"></span></th>
        <th data-sort="name" class="sortable" style="width: 25%;">Student Name <span class="sort-icon"></span></th>
    `;
    
    const totalSessions = state.activeSessions.length;
    const sessionWidth = totalSessions > 0 ? (45 / totalSessions) : 0;

    state.activeSessions.forEach(session => {
        const cleanName = session.replace(/_/g, ' ');
        const th = document.createElement('th');
        th.textContent = cleanName;
        th.style.width = `${sessionWidth}%`;
        elements.tableHeaderRow.appendChild(th);
    });

    elements.tableHeaders = document.querySelectorAll('#attendance-table th.sortable');
    initSortHeadersListeners();
}

function computeGridTransformation() {
    const gridRows = [];
    
    Object.keys(state.students).forEach(uid => {
        const meta = state.students[uid];
        const rowRecord = {
            uid: uid,
            rollNumber: meta.rollNumber || 'N/A',
            name: meta.name || 'Unknown Student',
            department: meta.department || 'N/A',
            year: meta.year || 'N/A',
            sessionsMap: {} 
        };

        state.activeSessions.forEach(session => {
            if (state.attendanceMap[session] === undefined) {
                // Session key node missing entirely from current selected date context
                rowRecord.sessionsMap[session] = 'NO_SESSION';
            } else {
                // Session exists: cross reference explicitly
                rowRecord.sessionsMap[session] = !!state.attendanceMap[session][uid];
            }
        });
        
        gridRows.push(rowRecord);
    });
    
    state.computedGrid = gridRows;
    applyFiltersAndSorting();
}

function applyFiltersAndSorting() {
    let output = [...state.computedGrid];
    const filters = state.activeFilters;
    
    if (filters.department !== 'All') {
        output = output.filter(item => item.department === filters.department);
    }
    
    if (filters.year !== 'All') {
        output = output.filter(item => item.year.toString() === filters.year.toString());
    }
    
    if (filters.searchQuery.trim() !== '') {
        const query = filters.searchQuery.toLowerCase().trim();
        output = output.filter(item => {
            return (item.uid && item.uid.toLowerCase().includes(query)) ||
                   (item.name && item.name.toLowerCase().includes(query)) ||
                   (item.rollNumber && item.rollNumber.toLowerCase().includes(query));
        });
    }
    
    const sortCol = state.sorting.column;
    const isAsc = state.sorting.direction === 'asc' ? 1 : -1;
    
    output.sort((a, b) => {
        let valA = (a[sortCol] || '').toString().toLowerCase();
        let valB = (b[sortCol] || '').toString().toLowerCase();
        
        if (!isNaN(valA) && !isNaN(valB)) {
            return (Number(valA) - Number(valB)) * isAsc;
        }
        return valA.localeCompare(valB) * isAsc;
    });
    
    state.filteredGrid = output;
    
    calculateSessionWiseStatistics();
    renderGridView();
}

function calculateSessionWiseStatistics() {
    const totalCount = state.filteredGrid.length;
    
    state.activeSessions.forEach(session => {
        const totalEl = document.getElementById(`total-${session}`);
        const presentEl = document.getElementById(`present-${session}`);
        const absentEl = document.getElementById(`absent-${session}`);
        const percentEl = document.getElementById(`percent-${session}`);

        // Skip computational logic execution updates if database node path missing entirely
        if (state.attendanceMap[session] === undefined) {
            if (totalEl) totalEl.textContent = '---';
            if (presentEl) presentEl.textContent = '---';
            if (absentEl) absentEl.textContent = '---';
            if (percentEl) percentEl.textContent = '---';
            return;
        }

        let presentCount = 0;
        let absentCount = 0;
        
        state.filteredGrid.forEach(item => {
            if (item.sessionsMap && item.sessionsMap[session] === true) {
                presentCount++;
            } else if (item.sessionsMap && item.sessionsMap[session] === false) {
                absentCount++;
            }
        });

        if (totalEl) totalEl.textContent = totalCount;
        if (presentEl) presentEl.textContent = presentCount;
        if (absentEl) absentEl.textContent = absentCount;
        if (percentEl) {
            percentEl.textContent = totalCount > 0 ? `${((presentCount / totalCount) * 100).toFixed(1)}%` : '0%';
        }
    });
}

function renderGridView() {
    const body = elements.tableBody;
    body.innerHTML = '';
    
    const totalRecords = state.filteredGrid.length;
    elements.totalRows.textContent = totalRecords;
    
    if (totalRecords === 0) {
        elements.emptyState.classList.remove('hidden');
        updatePaginationDisplayControls(0);
        return;
    } else {
        elements.emptyState.classList.add('hidden');
    }
    
    const size = state.pagination.pageSize;
    const pageIndex = state.pagination.currentPage;
    const startIndex = (pageIndex - 1) * size;
    const endIndex = Math.min(startIndex + size, totalRecords);
    
    updatePaginationDisplayControls(totalRecords, startIndex, endIndex);
    
    const itemsToRender = state.filteredGrid.slice(startIndex, endIndex);
    
    itemsToRender.forEach(rowItem => {
        const tr = document.createElement('tr');
        
        let dynamicColumnsHtml = '';
        state.activeSessions.forEach(session => {
            const status = rowItem.sessionsMap && rowItem.sessionsMap[session];
            dynamicColumnsHtml += `<td>${renderBadge(status)}</td>`;
        });
        
        tr.innerHTML = `
            <td>${escapeHtml(rowItem.uid)}</td>
            <td>${escapeHtml(rowItem.rollNumber)}</td>
            <td><strong>${escapeHtml(rowItem.name)}</strong></td>
            ${dynamicColumnsHtml}
        `;
        body.appendChild(tr);
    });
}

function renderBadge(status) {
    if (status === 'NO_SESSION') {
        return `<span style="color: var(--text-muted); font-weight: 600; padding-left: 12px;">---</span>`;
    }
    if (status === true) {
        return `<span class="badge badge-present">🟢 Present</span>`;
    }
    return `<span class="badge badge-absent">🔴 Absent</span>`;
}

function updatePaginationDisplayControls(total, start = 0, end = 0) {
    elements.pageStart.textContent = total === 0 ? 0 : start + 1;
    elements.pageEnd.textContent = end;
    elements.pageCurrent.textContent = state.pagination.currentPage;
    
    const maxPage = Math.ceil(total / state.pagination.pageSize) || 1;
    
    elements.btnPrev.disabled = state.pagination.currentPage <= 1;
    elements.btnNext.disabled = state.pagination.currentPage >= maxPage;
}

function initEventListeners() {
    elements.filterDate.addEventListener('change', (e) => {
        state.activeFilters.date = e.target.value;
        state.pagination.currentPage = 1;
        showLoading(true);
        setupAttendanceRealtimeListener();
    });
    
    elements.filterDept.addEventListener('change', (e) => {
        state.activeFilters.department = e.target.value;
        state.pagination.currentPage = 1;
        applyFiltersAndSorting();
    });
    
    elements.filterYear.addEventListener('change', (e) => {
        state.activeFilters.year = e.target.value;
        state.pagination.currentPage = 1;
        applyFiltersAndSorting();
    });
    
    elements.searchBox.addEventListener('input', (e) => {
        state.activeFilters.searchQuery = e.target.value;
        state.pagination.currentPage = 1;
        applyFiltersAndSorting();
    });
    
    elements.btnPrev.addEventListener('click', () => {
        if (state.pagination.currentPage > 1) {
            state.pagination.currentPage--;
            renderGridView();
        }
    });
    
    elements.btnNext.addEventListener('click', () => {
        const maxPage = Math.ceil(state.filteredGrid.length / state.pagination.pageSize);
        if (state.pagination.currentPage < maxPage) {
            state.pagination.currentPage++;
            renderGridView();
        }
    });
}

function initSortHeadersListeners() {
    elements.tableHeaders.forEach(th => {
        const field = th.getAttribute('data-sort');
        if (state.sorting.column === field) {
            th.classList.add(state.sorting.direction);
        }

        th.addEventListener('click', () => {
            const currentField = th.getAttribute('data-sort');
            
            if (state.sorting.column === currentField) {
                state.sorting.direction = state.sorting.direction === 'asc' ? 'desc' : 'asc';
            } else {
                state.sorting.column = currentField;
                state.sorting.direction = 'asc';
            }
            
            elements.tableHeaders.forEach(h => h.classList.remove('asc', 'desc'));
            th.classList.add(state.sorting.direction);
            applyFiltersAndSorting();
        });
    });
}

function showLoading(isVisible) {
    if (isVisible) elements.loadingSpinner.classList.remove('hidden');
    else elements.loadingSpinner.classList.add('hidden');
}

function showErrorPanel(isVisible) {
    if (isVisible) elements.errorPanel.classList.remove('hidden');
    else elements.errorPanel.classList.add('hidden');
}

function escapeHtml(str) {
    if (!str) return '';
    return str.toString()
              .replace(/&/g, "&amp;")
              .replace(/</g, "&lt;")
              .replace(/>/g, "&gt;")
              .replace(/"/g, "&quot;")
              .replace(/'/g, "&#039;");
}