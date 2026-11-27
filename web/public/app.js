// EventFlow Web Frontend Client

const API_BASE = '';
let currentEvents = [];
let currentUser = null;
let authToken = localStorage.getItem('eventflow_token') || null;

// --- TABS & DATE PICKER CONTROLLER ---

document.addEventListener('DOMContentLoaded', async () => {
  setupTabs();
  initEventDatePicker();
  await checkAuthSession();
  loadAllData();
});

function getAuthHeaders(extra = {}) {
  const headers = { ...extra };
  if (authToken) {
    headers['Authorization'] = `Bearer ${authToken}`;
  }
  return headers;
}

// --- AUTHENTICATION & SESSION MANAGEMENT ---

async function checkAuthSession() {
  if (!authToken) {
    currentUser = null;
    renderHeaderUser();
    applyRoleUIMode();
    return;
  }

  try {
    const res = await fetch(`${API_BASE}/api/auth/me`, {
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (data.success && data.user) {
      currentUser = data.user;
    } else {
      currentUser = null;
      authToken = null;
      localStorage.removeItem('eventflow_token');
    }
  } catch (err) {
    console.warn('Auth check error:', err);
    currentUser = null;
  }

  renderHeaderUser();
  applyRoleUIMode();
}

function renderHeaderUser() {
  const container = document.getElementById('header-user-section');
  if (!container) return;

  if (currentUser) {
    const isOrg = currentUser.role === 'organizer';
    const roleBadge = isOrg
      ? `<span class="badge-organizer">Organizer</span>`
      : `<span class="badge-attendee">Student Attendee</span>`;

    container.innerHTML = `
      <div class="user-profile-pill">
        <div class="user-avatar">${currentUser.name ? currentUser.name.charAt(0).toUpperCase() : 'U'}</div>
        <div class="user-info-text">
          <span class="user-name">${escapeHtml(currentUser.name)}</span>
          ${roleBadge}
        </div>
        <button class="btn-logout" onclick="handleLogout()" title="Log Out">Log Out</button>
      </div>
    `;
  } else {
    container.innerHTML = `
      <button class="btn btn-outline btn-sm" onclick="openAuthModal('login')">Sign In</button>
      <button class="btn btn-primary btn-sm" onclick="openAuthModal('register')">Register</button>
    `;
  }
}

function applyRoleUIMode() {
  const isOrg = currentUser && currentUser.role === 'organizer';
  const createEventBtn = document.getElementById('btn-create-event-header');
  if (createEventBtn) {
    createEventBtn.style.display = isOrg ? 'inline-flex' : 'none';
  }

  // Toggle tabs visibility
  const organizerTabs = document.querySelectorAll('.organizer-only-tab');
  organizerTabs.forEach(tab => {
    tab.style.display = isOrg ? 'inline-flex' : 'none';
  });

  // Dynamic tab labels
  const regTabLabel = document.querySelector('#tab-nav-registrations .tab-label');
  if (regTabLabel) {
    regTabLabel.textContent = isOrg ? 'Manage Registrations' : 'My Tickets';
  }

  // Pre-fill participant registration form if attendee is logged in
  if (currentUser) {
    const regName = document.getElementById('reg-name');
    const regEmail = document.getElementById('reg-email');
    if (regName && !regName.value) regName.value = currentUser.name || '';
    if (regEmail && !regEmail.value) regEmail.value = currentUser.email || '';
  }
}

function openAuthModal(tab = 'login') {
  switchAuthTab(tab);
  openModal('auth-modal');
}

function switchAuthTab(tab) {
  const loginForm = document.getElementById('login-form');
  const regForm = document.getElementById('register-form');
  const title = document.getElementById('auth-modal-title');
  const tabLogin = document.getElementById('btn-auth-tab-login');
  const tabReg = document.getElementById('btn-auth-tab-register');

  if (tab === 'register') {
    loginForm.style.display = 'none';
    regForm.style.display = 'block';
    title.textContent = 'Create EventFlow Account';
    tabLogin.classList.remove('active');
    tabReg.classList.add('active');
  } else {
    loginForm.style.display = 'block';
    regForm.style.display = 'none';
    title.textContent = 'Sign in to EventFlow';
    tabLogin.classList.add('active');
    tabReg.classList.remove('active');
  }
}

function quickLogin(username, password) {
  document.getElementById('login-username').value = username;
  document.getElementById('login-password').value = password;
  document.getElementById('login-form').dispatchEvent(new Event('submit'));
}

async function handleLoginSubmit(e) {
  e.preventDefault();
  const username = document.getElementById('login-username').value.trim();
  const password = document.getElementById('login-password').value.trim();

  try {
    const res = await fetch(`${API_BASE}/api/auth/login`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ username, password })
    });
    const data = await res.json();
    if (!data.success) {
      showToast(data.error || 'Login failed', 'error');
      return;
    }

    authToken = data.token;
    currentUser = data.user;
    localStorage.setItem('eventflow_token', authToken);

    closeModal('auth-modal');
    document.getElementById('login-form').reset();
    renderHeaderUser();
    applyRoleUIMode();
    showToast(`Welcome back, ${currentUser.name}!`, 'success');
    loadAllData();
  } catch (err) {
    showToast('Failed to connect to authentication server', 'error');
  }
}

async function handleRegisterSubmit(e) {
  e.preventDefault();
  const role = document.getElementById('reg-user-role').value;
  const name = document.getElementById('reg-user-name').value.trim();
  const username = document.getElementById('reg-user-username').value.trim();
  const email = document.getElementById('reg-user-email').value.trim();
  const phone = document.getElementById('reg-user-phone').value.trim();
  const password = document.getElementById('reg-user-password').value.trim();

  try {
    const res = await fetch(`${API_BASE}/api/auth/register`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ role, name, username, email, phone, password })
    });
    const data = await res.json();
    if (!data.success) {
      showToast(data.error || 'Registration failed', 'error');
      return;
    }

    authToken = data.token;
    currentUser = data.user;
    localStorage.setItem('eventflow_token', authToken);

    closeModal('auth-modal');
    document.getElementById('register-form').reset();
    renderHeaderUser();
    applyRoleUIMode();
    showToast(`Account created! Logged in as ${currentUser.name}`, 'success');
    loadAllData();
  } catch (err) {
    showToast('Registration error', 'error');
  }
}

async function handleLogout() {
  try {
    await fetch(`${API_BASE}/api/auth/logout`, {
      method: 'POST',
      headers: getAuthHeaders()
    });
  } catch (err) {
    // ignore
  }

  authToken = null;
  currentUser = null;
  localStorage.removeItem('eventflow_token');
  renderHeaderUser();
  applyRoleUIMode();

  // Return to Events tab
  document.getElementById('tab-nav-events').click();
  showToast('Logged out safely', 'info');
  loadAllData();
}

// --- TABS CONTROLLER ---

function setupTabs() {
  const tabs = document.querySelectorAll('.tab-btn');
  tabs.forEach(btn => {
    btn.addEventListener('click', () => {
      tabs.forEach(t => t.classList.remove('active'));
      document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));

      btn.classList.add('active');
      const target = document.getElementById(btn.dataset.tab);
      if (target) target.classList.add('active');

      if (btn.dataset.tab === 'tab-events') loadEvents();
      if (btn.dataset.tab === 'tab-registrations') loadRegistrationsTable();
      if (btn.dataset.tab === 'tab-attendance') loadAttendanceTable();
      if (btn.dataset.tab === 'tab-expenses') loadExpensesTable();
      if (btn.dataset.tab === 'tab-reports') loadReportsTable();
    });
  });
}

// --- DATA FETCHING & SYNC ---

async function loadAllData() {
  await Promise.all([
    loadStats(),
    loadEvents(),
    loadRegistrationsTable(),
    loadExpensesTable()
  ]);
}

async function loadStats() {
  try {
    const res = await fetch(`${API_BASE}/api/stats`, {
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (!data.success) return;

    const s = data.stats;
    const isOrg = s.isOrganizer;

    const lbl1 = document.querySelector('.stats-grid .stat-card:nth-child(1) .stat-label');
    const val1 = document.getElementById('stat-active-events');
    const sub1 = document.getElementById('stat-total-events');

    const lbl2 = document.querySelector('.stats-grid .stat-card:nth-child(2) .stat-label');
    const val2 = document.getElementById('stat-registrations');
    const sub2 = document.getElementById('stat-participants');

    const lbl3 = document.querySelector('.stats-grid .stat-card:nth-child(3) .stat-label');
    const val3 = document.getElementById('stat-attendance-rate');
    const sub3 = document.getElementById('stat-attended-count');

    const lbl4 = document.querySelector('.stats-grid .stat-card:nth-child(4) .stat-label');
    const val4 = document.getElementById('stat-net-balance');
    const sub4 = document.getElementById('stat-fin-breakdown');

    if (isOrg) {
      lbl1.textContent = 'My Active Events';
      val1.textContent = s.activeEvents;
      sub1.textContent = s.scopeLabel || `Total: ${s.myEventsCount}`;

      lbl2.textContent = 'My Event Registrations';
      val2.textContent = s.totalRegistrations;
      sub2.textContent = `${s.totalAttended} Attendees checked in`;

      lbl3.textContent = 'Attendance Rate';
      val3.textContent = `${s.attendanceRate}%`;
      sub3.textContent = 'Average for my events';

      lbl4.textContent = 'Net Balance (My Events)';
      val4.textContent = `₹ ${s.netBalance}`;
      const net = parseFloat(s.netBalance);
      val4.style.color = net >= 0 ? '#10b981' : '#ef4444';
      sub4.textContent = `Rev: ₹${s.totalRevenue} | Exp: ₹${s.totalExpenses}`;
    } else {
      lbl1.textContent = 'Available Events';
      val1.textContent = s.availableEvents;
      sub1.textContent = `Total on Campus: ${s.totalEvents}`;

      lbl2.textContent = 'My Registered Tickets';
      val2.textContent = s.myRegistrations;
      sub2.textContent = s.myRegistrations > 0 ? 'Confirmed Registrations' : 'None yet';

      lbl3.textContent = 'My Checked-In Events';
      val3.textContent = s.myAttended;
      sub3.textContent = 'Attendance Verified';

      lbl4.textContent = 'Account Status';
      val4.textContent = currentUser ? 'Active Attendee' : 'Guest';
      val4.style.color = '#4f46e5';
      sub4.textContent = currentUser ? currentUser.email : 'Click Sign In to register';
    }
  } catch (err) {
    console.error('Failed to load stats', err);
  }
}

async function loadEvents() {
  try {
    const res = await fetch(`${API_BASE}/api/events`, {
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (!data.success) return;

    currentEvents = data.events;
    renderEventsGrid(currentEvents);
    populateEventDropdowns(currentEvents);
  } catch (err) {
    console.error('Failed to load events', err);
  }
}

function renderEventsGrid(events) {
  const container = document.getElementById('events-grid');
  if (!events.length) {
    container.innerHTML = `<div class="empty-state" style="grid-column: 1/-1;">No campus events found.</div>`;
    return;
  }

  container.innerHTML = events.map(ev => {
    const isCancelled = ev.status === 'Cancelled';
    const badgeClass = isCancelled ? 'badge-cancelled' : 'badge-active';
    const isOwner = Boolean(ev.isOwner);

    let statsSection = '';
    if (isOwner) {
      // Event Poster sees complete attendance and financial stats
      const pct = ev.capacity > 0 ? Math.min(100, Math.round((ev.registeredCount / ev.capacity) * 100)) : 0;
      statsSection = `
        <div class="capacity-bar-wrap">
          <div class="capacity-label-row">
            <span>Registrations (My Event)</span>
            <span>${ev.registeredCount} / ${ev.capacity} (${pct}%)</span>
          </div>
          <div class="progress-bar-container">
            <div class="progress-bar-fill" style="width: ${pct}%;"></div>
          </div>
        </div>
        <div style="background: var(--gray-50); border: 1px solid var(--gray-200); border-radius: var(--radius-sm); padding: 0.5rem 0.75rem; margin-bottom: 1rem; font-size: 0.78rem;">
          <div style="display: flex; justify-content: space-between; margin-bottom: 0.2rem;">
            <span>Revenue: <strong>₹ ${ev.revenue}</strong></span>
            <span>Expenses: <strong>₹ ${ev.totalExpenses}</strong></span>
          </div>
          <div style="display: flex; justify-content: space-between; font-weight: 700; color: ${parseFloat(ev.netBalance) >= 0 ? '#10b981' : '#ef4444'};">
            <span>Net Balance:</span>
            <span>₹ ${ev.netBalance}</span>
          </div>
        </div>
      `;
    } else {
      // Non-owner (Student Attendee or other organizers) only sees public capacity and organizer tag
      statsSection = `
        <div style="background: #f8fafc; border: 1px dashed var(--gray-300); border-radius: var(--radius-sm); padding: 0.65rem 0.75rem; margin-bottom: 1.25rem; font-size: 0.8rem;">
          <div style="display: flex; justify-content: space-between; align-items: center;">
            <span style="color: var(--gray-700);">Seats Available:</span>
            <strong style="color: ${ev.seatsLeft > 0 ? '#10b981' : '#ef4444'}; font-size: 0.95rem;">${ev.seatsLeft} / ${ev.capacity}</strong>
          </div>
          <div class="event-creator-tag">
            <svg viewBox="0 0 24 24" width="13" height="13" fill="none" stroke="currentColor" stroke-width="2"><path d="M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2"></path><circle cx="12" cy="7" r="4"></circle></svg>
            <span>Organized by <strong>@${escapeHtml(ev.createdBy || 'faculty')}</strong></span>
          </div>
        </div>
      `;
    }

    return `
      <div class="event-card">
        <div>
          <div class="event-card-header">
            <h3 class="event-card-title">${escapeHtml(ev.title)}</h3>
            <div style="display: flex; gap: 0.35rem; align-items: center;">
              ${isOwner ? '<span class="badge badge-owner">⭐ My Event</span>' : ''}
              <span class="badge ${badgeClass}">${ev.status}</span>
            </div>
          </div>

          <div class="event-meta-list">
            <div class="event-meta-item">
              <svg viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="4" width="18" height="18" rx="2" ry="2"></rect><line x1="16" y1="2" x2="16" y2="6"></line><line x1="8" y1="2" x2="8" y2="6"></line><line x1="3" y1="10" x2="21" y2="10"></line></svg>
              <span>${ev.date}</span>
            </div>
            <div class="event-meta-item">
              <svg viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="2"><path d="M21 10c0 7-9 13-9 13s-9-6-9-13a9 9 0 0 1 18 0z"></path><circle cx="12" cy="10" r="3"></circle></svg>
              <span>${escapeHtml(ev.venue)}</span>
            </div>
            ${isOwner ? `
              <div class="event-meta-item">
                <svg viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="2"><path d="M17 21v-2a4 4 0 0 0-4-4H5a4 4 0 0 0-4 4v2"></path><circle cx="9" cy="7" r="4"></circle></svg>
                <span>Attendance: <strong>${ev.attendedCount}/${ev.registeredCount}</strong> (${ev.attendanceRate}%)</span>
              </div>
            ` : ''}
          </div>

          ${statsSection}
        </div>

        <div class="event-card-footer">
          <div>
            <span style="font-size: 0.72rem; color: var(--gray-500); display: block;">Registration Fee</span>
            <span class="event-fee-val">${ev.registrationFee > 0 ? '₹ ' + ev.registrationFee.toFixed(2) : 'Free'}</span>
          </div>
          <div style="display: flex; gap: 0.5rem;">
            ${!isCancelled ? `
              <button class="btn btn-primary btn-sm" onclick="quickRegisterForEvent(${ev.id})">Register</button>
              ${isOwner ? `<button class="btn btn-danger-outline" onclick="cancelEvent(${ev.id}, '${escapeHtml(ev.title)}')">Cancel</button>` : ''}
            ` : `
              <span style="font-size: 0.78rem; color: var(--danger); font-weight: 600;">Event Cancelled</span>
            `}
          </div>
        </div>
      </div>
    `;
  }).join('');
}

function populateEventDropdowns(events) {
  const regSelect = document.getElementById('reg-event-select');
  const regFilter = document.getElementById('reg-filter-event');
  const attFilter = document.getElementById('attendance-filter-event');
  const expSelect = document.getElementById('exp-event-select');

  const activeEvents = events.filter(e => e.status === 'Active');

  if (regSelect) {
    regSelect.innerHTML = '<option value="">-- Choose an Event --</option>' +
      activeEvents.map(e => `<option value="${e.id}">${escapeHtml(e.title)} (${e.date})</option>`).join('');
  }

  if (regFilter) {
    const currentRegFilter = regFilter.value;
    regFilter.innerHTML = '<option value="">All Events</option>' +
      events.map(e => `<option value="${e.id}">${escapeHtml(e.title)}</option>`).join('');
    if (currentRegFilter) regFilter.value = currentRegFilter;
  }

  if (attFilter) {
    const currentAttFilter = attFilter.value;
    attFilter.innerHTML = '<option value="">Select an Event...</option>' +
      events.map(e => `<option value="${e.id}">${escapeHtml(e.title)} (${e.date})</option>`).join('');
    if (currentAttFilter) attFilter.value = currentAttFilter;
  }

  if (expSelect) {
    expSelect.innerHTML = '<option value="">-- Choose an Event --</option>' +
      events.map(e => `<option value="${e.id}">${escapeHtml(e.title)}</option>`).join('');
  }
}

// --- PARTICIPANT REGISTRATION ---

function handleEventSelectChange() {
  const eventId = parseInt(document.getElementById('reg-event-select').value, 10);
  const previewBox = document.getElementById('event-capacity-preview');
  if (!eventId) {
    previewBox.style.display = 'none';
    return;
  }

  const ev = currentEvents.find(e => e.id === eventId);
  if (!ev) return;

  previewBox.style.display = 'block';
  document.getElementById('preview-venue').textContent = `Venue: ${ev.venue}`;
  document.getElementById('preview-fee').textContent = ev.registrationFee > 0 ? `Fee: ₹ ${ev.registrationFee}` : 'Free';
  const pct = ev.capacity > 0 ? Math.min(100, Math.round(((ev.capacity - ev.seatsLeft) / ev.capacity) * 100)) : 0;
  document.getElementById('preview-progress').style.width = `${pct}%`;
  document.getElementById('preview-seats-left').textContent = `Available Seats: ${ev.seatsLeft}`;
  document.getElementById('preview-capacity').textContent = `Total Capacity: ${ev.capacity}`;

  const submitBtn = document.getElementById('reg-submit-btn');
  if (ev.seatsLeft <= 0) {
    submitBtn.disabled = true;
    submitBtn.textContent = 'Capacity Full (Registration Closed)';
  } else {
    submitBtn.disabled = false;
    submitBtn.textContent = 'Complete Registration';
  }
}

function quickRegisterForEvent(eventId) {
  if (!currentUser) {
    showToast('Please sign in or register an account first', 'info');
    openAuthModal('login');
    return;
  }

  const regTabBtn = document.querySelector('[data-tab="tab-register"]');
  if (regTabBtn) regTabBtn.click();
  const select = document.getElementById('reg-event-select');
  if (select) {
    select.value = eventId;
    handleEventSelectChange();
  }
}

async function handleRegistrationSubmit(e) {
  e.preventDefault();
  const eventId = parseInt(document.getElementById('reg-event-select').value, 10);
  const name = document.getElementById('reg-name').value;
  const email = document.getElementById('reg-email').value;
  const phone = document.getElementById('reg-phone').value;

  try {
    const res = await fetch(`${API_BASE}/api/registrations`, {
      method: 'POST',
      headers: getAuthHeaders({ 'Content-Type': 'application/json' }),
      body: JSON.stringify({ eventId, name, email, phone })
    });

    const data = await res.json();
    if (!data.success) {
      showToast(data.error || 'Registration failed', 'error');
      return;
    }

    const reg = data.registration;
    document.getElementById('ticket-id').textContent = `#${reg.id}`;
    document.getElementById('ticket-event-title').textContent = reg.eventTitle;
    document.getElementById('ticket-name').textContent = reg.participantName;
    document.getElementById('ticket-email').textContent = reg.email;
    document.getElementById('ticket-date').textContent = reg.registeredOn;

    openModal('ticket-modal');
    document.getElementById('registration-form').reset();
    document.getElementById('event-capacity-preview').style.display = 'none';

    showToast('Participant registered successfully!', 'success');
    loadAllData();
  } catch (err) {
    showToast('Server connection error', 'error');
  }
}

// --- MANAGE REGISTRATIONS TABLE (SCOPED) ---

async function loadRegistrationsTable() {
  const eventFilter = document.getElementById('reg-filter-event') ? document.getElementById('reg-filter-event').value : '';
  const url = eventFilter ? `${API_BASE}/api/registrations?eventId=${eventFilter}` : `${API_BASE}/api/registrations`;

  try {
    const res = await fetch(url, {
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (!data.success) return;

    renderRegistrationsRows(data.registrations);
  } catch (err) {
    console.error(err);
  }
}

function renderRegistrationsRows(registrations) {
  const tbody = document.getElementById('registrations-tbody');
  if (!tbody) return;

  const isAttendee = currentUser && currentUser.role === 'attendee';

  if (!registrations.length) {
    const emptyMsg = isAttendee
      ? 'You have not registered for any events yet. Browse events to get your tickets!'
      : 'No registration records found for your events.';
    tbody.innerHTML = `<tr><td colspan="7" class="empty-state">${emptyMsg}</td></tr>`;
    return;
  }

  tbody.innerHTML = registrations.map(r => `
    <tr>
      <td class="font-mono"><strong>#${r.id}</strong></td>
      <td><strong>${escapeHtml(r.participantName)}</strong></td>
      <td>
        <div>${escapeHtml(r.email)}</div>
        <div style="font-size: 0.75rem; color: var(--gray-500);">${escapeHtml(r.phone || '-')}</div>
      </td>
      <td>${escapeHtml(r.eventTitle)}</td>
      <td>
        <span class="badge ${r.attended ? 'badge-active' : 'badge-fee'}">
          ${r.attended ? 'PRESENT' : 'REGISTERED'}
        </span>
      </td>
      <td>${r.registeredOn}</td>
      <td>
        <button class="btn btn-danger-outline" onclick="cancelRegistration(${r.id})">Cancel</button>
      </td>
    </tr>
  `).join('');
}

function filterRegistrations() {
  const query = document.getElementById('reg-search-input').value.toLowerCase();
  const rows = document.querySelectorAll('#registrations-tbody tr');
  rows.forEach(row => {
    const text = row.textContent.toLowerCase();
    row.style.display = text.includes(query) ? '' : 'none';
  });
}

async function cancelRegistration(regId) {
  if (!confirm(`Are you sure you want to cancel Registration #${regId}?`)) return;

  try {
    const res = await fetch(`${API_BASE}/api/registrations/${regId}`, {
      method: 'DELETE',
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (data.success) {
      showToast('Registration cancelled', 'success');
      loadAllData();
      loadRegistrationsTable();
    } else {
      showToast(data.error || 'Failed to cancel', 'error');
    }
  } catch (err) {
    showToast('Server error', 'error');
  }
}

// --- ATTENDANCE DESK ---

async function loadAttendanceTable() {
  const eventId = document.getElementById('attendance-filter-event').value;
  const banner = document.getElementById('attendance-metric-banner');
  const tbody = document.getElementById('attendance-tbody');

  if (!eventId) {
    if (banner) banner.style.display = 'none';
    if (tbody) tbody.innerHTML = `<tr><td colspan="5" class="empty-state">Please select an event above to view attendee check-in.</td></tr>`;
    return;
  }

  try {
    const [regsRes, evRes] = await Promise.all([
      fetch(`${API_BASE}/api/registrations?eventId=${eventId}`, { headers: getAuthHeaders() }),
      fetch(`${API_BASE}/api/events`, { headers: getAuthHeaders() })
    ]);

    const regsData = await regsRes.json();
    const evData = await evRes.json();

    const ev = (evData.events || []).find(e => e.id === parseInt(eventId, 10));
    if (ev) {
      banner.style.display = 'flex';
      document.getElementById('att-banner-event-title').textContent = ev.title;
      document.getElementById('att-pill-registered').textContent = `Registered: ${ev.registeredCount}`;
      document.getElementById('att-pill-present').textContent = `Present: ${ev.attendedCount}`;
      const absent = Math.max(0, ev.registeredCount - ev.attendedCount);
      document.getElementById('att-pill-absent').textContent = `Absent: ${absent}`;
      document.getElementById('att-pill-rate').textContent = `Attendance: ${ev.attendanceRate}%`;
    }

    const regs = regsData.registrations || [];
    if (!regs.length) {
      tbody.innerHTML = `<tr><td colspan="5" class="empty-state">No participants registered for this event yet.</td></tr>`;
      return;
    }

    tbody.innerHTML = regs.map(r => `
      <tr>
        <td class="font-mono"><strong>#${r.id}</strong></td>
        <td><strong>${escapeHtml(r.participantName)}</strong></td>
        <td>${escapeHtml(r.email)} (${escapeHtml(r.phone || '-')})</td>
        <td>
          <span class="badge ${r.attended ? 'badge-active' : 'badge-cancelled'}">
            ${r.attended ? 'PRESENT' : 'ABSENT'}
          </span>
        </td>
        <td>
          <button class="btn-toggle-att ${r.attended ? 'present' : 'absent'}" onclick="toggleAttendance(${r.id}, ${!r.attended})">
            ${r.attended ? '✓ Present (Click to mark absent)' : 'Mark Present'}
          </button>
        </td>
      </tr>
    `).join('');
  } catch (err) {
    console.error(err);
  }
}

async function toggleAttendance(regId, markAttended) {
  try {
    const res = await fetch(`${API_BASE}/api/registrations/${regId}/attendance`, {
      method: 'POST',
      headers: getAuthHeaders({ 'Content-Type': 'application/json' }),
      body: JSON.stringify({ attended: markAttended })
    });
    const data = await res.json();
    if (data.success) {
      showToast(markAttended ? 'Attendee checked in!' : 'Marked absent', 'success');
      loadAttendanceTable();
      loadStats();
    } else {
      showToast(data.error || 'Failed to update attendance', 'error');
    }
  } catch (err) {
    showToast('Failed to update attendance', 'error');
  }
}

// --- EXPENSES ---

async function loadExpensesTable() {
  try {
    const res = await fetch(`${API_BASE}/api/expenses`, {
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (!data.success) return;

    const tbody = document.getElementById('expenses-tbody');
    if (!tbody) return;

    if (!data.expenses.length) {
      tbody.innerHTML = `<tr><td colspan="7" class="empty-state">No expense records logged for your events.</td></tr>`;
      return;
    }

    tbody.innerHTML = data.expenses.map(e => `
      <tr>
        <td class="font-mono">#${e.id}</td>
        <td>${escapeHtml(e.eventTitle)}</td>
        <td><strong>${escapeHtml(e.category)}</strong></td>
        <td>${escapeHtml(e.description)}</td>
        <td class="font-mono">₹ ${e.amount.toFixed(2)}</td>
        <td>${e.expenseDate}</td>
        <td>
          <button class="btn btn-danger-outline" onclick="deleteExpense(${e.id})">Delete</button>
        </td>
      </tr>
    `).join('');
  } catch (err) {
    console.error(err);
  }
}

async function handleCreateExpense(e) {
  e.preventDefault();
  const eventId = parseInt(document.getElementById('exp-event-select').value, 10);
  const category = document.getElementById('exp-category').value;
  const description = document.getElementById('exp-description').value;
  const amount = parseFloat(document.getElementById('exp-amount').value);
  const expenseDate = document.getElementById('exp-date').value;

  try {
    const res = await fetch(`${API_BASE}/api/expenses`, {
      method: 'POST',
      headers: getAuthHeaders({ 'Content-Type': 'application/json' }),
      body: JSON.stringify({ eventId, category, description, amount, expenseDate })
    });
    const data = await res.json();
    if (data.success) {
      closeModal('add-expense-modal');
      document.getElementById('create-expense-form').reset();
      showToast('Expense recorded successfully', 'success');
      loadExpensesTable();
      loadStats();
      loadEvents();
    } else {
      showToast(data.error || 'Failed to add expense', 'error');
    }
  } catch (err) {
    showToast('Server connection error', 'error');
  }
}

async function deleteExpense(expId) {
  if (!confirm(`Delete expense #${expId}?`)) return;
  try {
    const res = await fetch(`${API_BASE}/api/expenses/${expId}`, {
      method: 'DELETE',
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (data.success) {
      showToast('Expense removed', 'success');
      loadExpensesTable();
      loadStats();
      loadEvents();
    } else {
      showToast(data.error || 'Failed to delete expense', 'error');
    }
  } catch (err) {
    showToast('Failed to delete expense', 'error');
  }
}

// --- INTERACTIVE DATE PICKER (DROPDOWNS & MINI CALENDAR) ---

const MONTH_NAMES = [
  "January", "February", "March", "April", "May", "June",
  "July", "August", "September", "October", "November", "December"
];

let eventDatePickerState = {
  selectedYear: new Date().getFullYear(),
  selectedMonth: new Date().getMonth() + 1,
  selectedDay: new Date().getDate(),
  viewYear: new Date().getFullYear(),
  viewMonth: new Date().getMonth() + 1
};

function initEventDatePicker(initialDateStr) {
  let d = new Date();
  if (initialDateStr && /^\d{4}-\d{2}-\d{2}$/.test(initialDateStr)) {
    const parts = initialDateStr.split('-');
    d = new Date(parseInt(parts[0], 10), parseInt(parts[1], 10) - 1, parseInt(parts[2], 10));
  }

  eventDatePickerState.selectedYear = d.getFullYear();
  eventDatePickerState.selectedMonth = d.getMonth() + 1;
  eventDatePickerState.selectedDay = d.getDate();
  eventDatePickerState.viewYear = d.getFullYear();
  eventDatePickerState.viewMonth = d.getMonth() + 1;

  populateYearDropdown(eventDatePickerState.selectedYear);
  const monthSelect = document.getElementById('event-month-select');
  if (monthSelect) {
    monthSelect.value = String(eventDatePickerState.selectedMonth).padStart(2, '0');
  }

  populateDayDropdown(eventDatePickerState.selectedYear, eventDatePickerState.selectedMonth, eventDatePickerState.selectedDay);
  updateSelectedDateDisplay();
  renderMiniCalendar();
}

function populateYearDropdown(selectedYear) {
  const yearSelect = document.getElementById('event-year-select');
  if (!yearSelect) return;

  const currentYear = new Date().getFullYear();
  const startYear = Math.min(currentYear, selectedYear);
  const endYear = currentYear + 8;

  let html = '';
  for (let y = startYear; y <= endYear; y++) {
    html += `<option value="${y}" ${y === selectedYear ? 'selected' : ''}>${y}</option>`;
  }
  yearSelect.innerHTML = html;
}

function populateDayDropdown(year, month, selectedDay) {
  const daySelect = document.getElementById('event-day-select');
  if (!daySelect) return;

  const daysInMonth = new Date(year, month, 0).getDate();
  let html = '';
  const dayToSelect = Math.min(selectedDay, daysInMonth);

  for (let d = 1; d <= daysInMonth; d++) {
    const val = String(d).padStart(2, '0');
    html += `<option value="${val}" ${d === dayToSelect ? 'selected' : ''}>${val}</option>`;
  }
  daySelect.innerHTML = html;
  eventDatePickerState.selectedDay = dayToSelect;
}

function onDateDropdownChange() {
  const year = parseInt(document.getElementById('event-year-select').value, 10);
  const month = parseInt(document.getElementById('event-month-select').value, 10);
  let day = parseInt(document.getElementById('event-day-select').value, 10);

  eventDatePickerState.selectedYear = year;
  eventDatePickerState.selectedMonth = month;
  eventDatePickerState.viewYear = year;
  eventDatePickerState.viewMonth = month;

  populateDayDropdown(year, month, day);
  updateSelectedDateDisplay();
  renderMiniCalendar();
}

function updateSelectedDateDisplay() {
  const y = eventDatePickerState.selectedYear;
  const m = String(eventDatePickerState.selectedMonth).padStart(2, '0');
  const d = String(eventDatePickerState.selectedDay).padStart(2, '0');
  const dateStr = `${y}-${m}-${d}`;

  const hiddenInput = document.getElementById('event-date');
  if (hiddenInput) hiddenInput.value = dateStr;

  const preview = document.getElementById('event-date-preview');
  if (preview) {
    const dateObj = new Date(y, eventDatePickerState.selectedMonth - 1, eventDatePickerState.selectedDay);
    const dayName = dateObj.toLocaleDateString('en-US', { weekday: 'short' });
    const monthName = MONTH_NAMES[eventDatePickerState.selectedMonth - 1];
    preview.innerHTML = `Selected Date: <strong>${dayName}, ${eventDatePickerState.selectedDay} ${monthName} ${y}</strong> (${dateStr})`;
  }
}

function toggleMiniCalendar() {
  const wrapper = document.getElementById('event-cal-wrapper');
  const btn = document.getElementById('btn-toggle-event-cal');
  if (!wrapper) return;

  const isHidden = wrapper.style.display === 'none' || !wrapper.style.display;
  wrapper.style.display = isHidden ? 'block' : 'none';
  if (btn) {
    btn.classList.toggle('active', isHidden);
  }
  if (isHidden) {
    eventDatePickerState.viewYear = eventDatePickerState.selectedYear;
    eventDatePickerState.viewMonth = eventDatePickerState.selectedMonth;
    renderMiniCalendar();
  }
}

function changeCalMonth(offset) {
  let m = eventDatePickerState.viewMonth + offset;
  let y = eventDatePickerState.viewYear;

  if (m > 12) {
    m = 1;
    y++;
  } else if (m < 1) {
    m = 12;
    y--;
  }

  eventDatePickerState.viewMonth = m;
  eventDatePickerState.viewYear = y;
  renderMiniCalendar();
}

function renderMiniCalendar() {
  const titleEl = document.getElementById('mini-cal-month-year');
  const gridEl = document.getElementById('mini-cal-days-grid');
  if (!titleEl || !gridEl) return;

  const vYear = eventDatePickerState.viewYear;
  const vMonth = eventDatePickerState.viewMonth;

  titleEl.textContent = `${MONTH_NAMES[vMonth - 1]} ${vYear}`;

  const firstDayIndex = new Date(vYear, vMonth - 1, 1).getDay();
  const totalDays = new Date(vYear, vMonth, 0).getDate();

  const today = new Date();
  const isCurrentMonthToday = today.getFullYear() === vYear && (today.getMonth() + 1) === vMonth;

  let daysHtml = '';

  for (let i = 0; i < firstDayIndex; i++) {
    daysHtml += `<div class="cal-day-cell empty"></div>`;
  }

  for (let day = 1; day <= totalDays; day++) {
    const isSelected = (
      vYear === eventDatePickerState.selectedYear &&
      vMonth === eventDatePickerState.selectedMonth &&
      day === eventDatePickerState.selectedDay
    );
    const isToday = isCurrentMonthToday && today.getDate() === day;

    let cellClasses = 'cal-day-cell';
    if (isSelected) cellClasses += ' selected';
    if (isToday) cellClasses += ' today';

    daysHtml += `
      <div class="${cellClasses}" onclick="selectCalDay(${day})">
        ${day}
      </div>
    `;
  }

  gridEl.innerHTML = daysHtml;
}

function selectCalDay(day) {
  eventDatePickerState.selectedYear = eventDatePickerState.viewYear;
  eventDatePickerState.selectedMonth = eventDatePickerState.viewMonth;
  eventDatePickerState.selectedDay = day;

  const yearSelect = document.getElementById('event-year-select');
  const monthSelect = document.getElementById('event-month-select');
  if (yearSelect) yearSelect.value = eventDatePickerState.selectedYear;
  if (monthSelect) monthSelect.value = String(eventDatePickerState.selectedMonth).padStart(2, '0');

  populateDayDropdown(eventDatePickerState.selectedYear, eventDatePickerState.selectedMonth, day);
  updateSelectedDateDisplay();
  renderMiniCalendar();
}

// --- CREATE EVENT ---

async function handleCreateEvent(e) {
  e.preventDefault();
  const title = document.getElementById('event-title').value;
  const date = document.getElementById('event-date').value;
  const venue = document.getElementById('event-venue').value;
  const capacity = parseInt(document.getElementById('event-capacity').value, 10);
  const registrationFee = parseFloat(document.getElementById('event-fee').value);

  try {
    const res = await fetch(`${API_BASE}/api/events`, {
      method: 'POST',
      headers: getAuthHeaders({ 'Content-Type': 'application/json' }),
      body: JSON.stringify({ title, date, venue, capacity, registrationFee })
    });

    const data = await res.json();
    if (data.success) {
      closeModal('add-event-modal');
      document.getElementById('create-event-form').reset();
      showToast('Event created successfully!', 'success');
      loadAllData();
    } else {
      showToast(data.error || 'Failed to create event', 'error');
    }
  } catch (err) {
    showToast('Server error', 'error');
  }
}

async function cancelEvent(eventId, title) {
  if (!confirm(`Are you sure you want to cancel the event "${title}"?`)) return;

  try {
    const res = await fetch(`${API_BASE}/api/events/${eventId}`, {
      method: 'DELETE',
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (data.success) {
      showToast('Event status updated to Cancelled', 'success');
      loadAllData();
    } else {
      showToast(data.error || 'Failed to cancel', 'error');
    }
  } catch (err) {
    showToast('Server connection error', 'error');
  }
}

function filterEvents() {
  const query = document.getElementById('event-search-input').value.toLowerCase();
  const filtered = currentEvents.filter(e =>
    e.title.toLowerCase().includes(query) || e.venue.toLowerCase().includes(query)
  );
  renderEventsGrid(filtered);
}

// --- REPORTS & EXPORT ---

async function loadReportsTable() {
  try {
    const res = await fetch(`${API_BASE}/api/events`, {
      headers: getAuthHeaders()
    });
    const data = await res.json();
    if (!data.success) return;

    const tbody = document.getElementById('reports-tbody');
    if (!tbody) return;

    const myEvents = data.events.filter(e => e.isOwner);

    if (!myEvents.length) {
      tbody.innerHTML = `<tr><td colspan="11" class="empty-state">No events posted by your account yet.</td></tr>`;
      return;
    }

    tbody.innerHTML = myEvents.map(ev => {
      const net = parseFloat(ev.netBalance);
      const netColor = net >= 0 ? '#10b981' : '#ef4444';

      return `
        <tr>
          <td class="font-mono">#${ev.id}</td>
          <td><strong>${escapeHtml(ev.title)}</strong></td>
          <td>${ev.date}</td>
          <td>${ev.capacity}</td>
          <td>${ev.registeredCount}</td>
          <td>${ev.attendedCount}</td>
          <td>${ev.attendanceRate}%</td>
          <td class="font-mono">₹ ${ev.revenue}</td>
          <td class="font-mono">₹ ${ev.totalExpenses}</td>
          <td class="font-mono" style="font-weight: 700; color: ${netColor}">₹ ${ev.netBalance}</td>
          <td>
            <a href="${API_BASE}/api/export?eventId=${ev.id}&token=${authToken || ''}" class="btn btn-outline btn-sm" download>
              CSV
            </a>
          </td>
        </tr>
      `;
    }).join('');
  } catch (err) {
    console.error(err);
  }
}

function downloadOverallCsv() {
  window.location.href = `${API_BASE}/api/export?token=${authToken || ''}`;
}

// --- MODAL UTILS ---

function openModal(id) {
  const m = document.getElementById(id);
  if (m) m.classList.add('show');
  if (id === 'add-event-modal') {
    initEventDatePicker();
  }
}

function closeModal(id) {
  const m = document.getElementById(id);
  if (m) m.classList.remove('show');
}

// Close modals when clicking backdrop
window.addEventListener('click', (e) => {
  if (e.target.classList.contains('modal-backdrop')) {
    e.target.classList.remove('show');
  }
});

// --- TOAST NOTIFICATIONS ---

function showToast(message, type = 'info') {
  const container = document.getElementById('toast-container');
  const toast = document.createElement('div');
  toast.className = `toast toast-${type}`;
  toast.textContent = message;
  container.appendChild(toast);

  setTimeout(() => {
    toast.style.opacity = '0';
    toast.style.transform = 'translateY(8px)';
    toast.style.transition = 'all 0.25s ease';
    setTimeout(() => toast.remove(), 250);
  }, 3500);
}

function escapeHtml(str) {
  if (!str) return '';
  return String(str)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#039;');
}
