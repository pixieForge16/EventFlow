const http = require('http');
const fs = require('fs');
const path = require('path');
const url = require('url');
const crypto = require('crypto');

const PORT = process.env.PORT || 3000;
const DATA_DIR = path.resolve(__dirname, '..', 'data');
const PUBLIC_DIR = path.resolve(__dirname, 'public');

// --- CSV UTILS ---

function parseCsvLine(line) {
  const fields = [];
  let field = '';
  let inQuotes = false;
  for (let i = 0; i < line.length; i++) {
    const c = line[i];
    if (inQuotes) {
      if (c === '"') {
        if (i + 1 < line.length && line[i + 1] === '"') {
          field += '"';
          i++;
        } else {
          inQuotes = false;
        }
      } else {
        field += c;
      }
    } else {
      if (c === '"') {
        inQuotes = true;
      } else if (c === ',') {
        fields.push(field);
        field = '';
      } else if (c !== '\r') {
        field += c;
      }
    }
  }
  fields.push(field);
  return fields;
}

function escapeCsvField(val) {
  const str = String(val == null ? '' : val);
  if (str.includes(',') || str.includes('"') || str.includes('\n') || str.includes('\r')) {
    return `"${str.replace(/"/g, '""')}"`;
  }
  return str;
}

function atomicWrite(filePath, content) {
  const tempPath = filePath + '.tmp';
  fs.writeFileSync(tempPath, content, 'utf8');
  fs.renameSync(tempPath, filePath);
}

// --- PASSWORD & SESSION HELPERS ---

const PASSWORD_SALT = 'eventflow_salt';
const activeSessions = new Map(); // token -> user object

function hashPassword(password) {
  return crypto.createHash('sha256').update(password + PASSWORD_SALT).digest('hex');
}

function generateToken() {
  return crypto.randomBytes(24).toString('hex');
}

function getAuthUser(req) {
  const authHeader = req.headers['authorization'] || req.headers['x-auth-token'];
  let token = null;
  if (authHeader) {
    if (authHeader.startsWith('Bearer ')) {
      token = authHeader.slice(7).trim();
    } else {
      token = authHeader.trim();
    }
  }
  if (!token) {
    const parsed = url.parse(req.url, true);
    token = parsed.query && parsed.query.token;
  }
  if (!token) return null;
  return activeSessions.get(token) || null;
}

// --- DATA ACCESS LAYER ---

function getUsersFilePath() { return path.join(DATA_DIR, 'users.csv'); }
function getEventsFilePath() { return path.join(DATA_DIR, 'events.csv'); }
function getParticipantsFilePath() { return path.join(DATA_DIR, 'participants.csv'); }
function getRegistrationsFilePath() { return path.join(DATA_DIR, 'registrations.csv'); }
function getExpensesFilePath() { return path.join(DATA_DIR, 'expenses.csv'); }

function loadUsers() {
  const p = getUsersFilePath();
  if (!fs.existsSync(p)) return [];
  const lines = fs.readFileSync(p, 'utf8').split(/\r?\n/).filter(Boolean);
  const rows = [];
  for (let i = 1; i < lines.length; i++) {
    const cols = parseCsvLine(lines[i]);
    if (cols.length >= 6) {
      rows.push({
        id: parseInt(cols[0], 10),
        username: cols[1],
        passwordHash: cols[2],
        name: cols[3],
        email: cols[4],
        role: cols[5], // 'organizer' | 'attendee'
        createdAt: cols[6] || ''
      });
    }
  }
  return rows;
}

function saveUsers(users) {
  let content = 'id,username,password_hash,name,email,role,created_at\n';
  for (const u of users) {
    content += `${u.id},${escapeCsvField(u.username)},${escapeCsvField(u.passwordHash)},${escapeCsvField(u.name)},${escapeCsvField(u.email)},${escapeCsvField(u.role)},${escapeCsvField(u.createdAt)}\n`;
  }
  atomicWrite(getUsersFilePath(), content);
}

function loadEvents() {
  const p = getEventsFilePath();
  if (!fs.existsSync(p)) return [];
  const lines = fs.readFileSync(p, 'utf8').split(/\r?\n/).filter(Boolean);
  const rows = [];
  for (let i = 1; i < lines.length; i++) {
    const cols = parseCsvLine(lines[i]);
    if (cols.length >= 7) {
      rows.push({
        id: parseInt(cols[0], 10),
        title: cols[1],
        date: cols[2],
        venue: cols[3],
        capacity: parseInt(cols[4], 10),
        registrationFee: parseFloat(cols[5]) || 0,
        status: cols[6],
        createdBy: cols[7] || 'admin'
      });
    }
  }
  return rows;
}

function saveEvents(events) {
  let content = 'id,title,date,venue,capacity,registration_fee,status,created_by\n';
  for (const ev of events) {
    content += `${ev.id},${escapeCsvField(ev.title)},${escapeCsvField(ev.date)},${escapeCsvField(ev.venue)},${ev.capacity},${ev.registrationFee.toFixed(2)},${escapeCsvField(ev.status)},${escapeCsvField(ev.createdBy || 'admin')}\n`;
  }
  atomicWrite(getEventsFilePath(), content);
}

function loadParticipants() {
  const p = getParticipantsFilePath();
  if (!fs.existsSync(p)) return [];
  const lines = fs.readFileSync(p, 'utf8').split(/\r?\n/).filter(Boolean);
  const rows = [];
  for (let i = 1; i < lines.length; i++) {
    const cols = parseCsvLine(lines[i]);
    if (cols.length >= 4) {
      rows.push({
        id: parseInt(cols[0], 10),
        name: cols[1],
        email: cols[2],
        phone: cols[3]
      });
    }
  }
  return rows;
}

function saveParticipants(participants) {
  let content = 'id,name,email,phone\n';
  for (const p of participants) {
    content += `${p.id},${escapeCsvField(p.name)},${escapeCsvField(p.email)},${escapeCsvField(p.phone)}\n`;
  }
  atomicWrite(getParticipantsFilePath(), content);
}

function loadRegistrations() {
  const p = getRegistrationsFilePath();
  if (!fs.existsSync(p)) return [];
  const lines = fs.readFileSync(p, 'utf8').split(/\r?\n/).filter(Boolean);
  const rows = [];
  for (let i = 1; i < lines.length; i++) {
    const cols = parseCsvLine(lines[i]);
    if (cols.length >= 5) {
      rows.push({
        id: parseInt(cols[0], 10),
        eventId: parseInt(cols[1], 10),
        participantId: parseInt(cols[2], 10),
        attended: cols[3] === '1' || cols[3].toLowerCase() === 'true',
        registeredOn: cols[4]
      });
    }
  }
  return rows;
}

function saveRegistrations(registrations) {
  let content = 'id,event_id,participant_id,attended,registered_on\n';
  for (const r of registrations) {
    content += `${r.id},${r.eventId},${r.participantId},${r.attended ? 1 : 0},${escapeCsvField(r.registeredOn)}\n`;
  }
  atomicWrite(getRegistrationsFilePath(), content);
}

function loadExpenses() {
  const p = getExpensesFilePath();
  if (!fs.existsSync(p)) return [];
  const lines = fs.readFileSync(p, 'utf8').split(/\r?\n/).filter(Boolean);
  const rows = [];
  for (let i = 1; i < lines.length; i++) {
    const cols = parseCsvLine(lines[i]);
    if (cols.length >= 6) {
      rows.push({
        id: parseInt(cols[0], 10),
        eventId: parseInt(cols[1], 10),
        category: cols[2],
        description: cols[3],
        amount: parseFloat(cols[4]) || 0,
        expenseDate: cols[5]
      });
    }
  }
  return rows;
}

function saveExpenses(expenses) {
  let content = 'id,event_id,category,description,amount,expense_date\n';
  for (const e of expenses) {
    content += `${e.id},${e.eventId},${escapeCsvField(e.category)},${escapeCsvField(e.description)},${e.amount.toFixed(2)},${escapeCsvField(e.expenseDate)}\n`;
  }
  atomicWrite(getExpensesFilePath(), content);
}

// --- SERVER & ROUTER ---

function sendJson(res, statusCode, data) {
  res.writeHead(statusCode, {
    'Content-Type': 'application/json; charset=utf-8',
    'Access-Control-Allow-Origin': '*',
    'Access-Control-Allow-Methods': 'GET, POST, PUT, DELETE, OPTIONS',
    'Access-Control-Allow-Headers': 'Content-Type, Authorization, x-auth-token'
  });
  res.end(JSON.stringify(data));
}

function sendError(res, statusCode, message) {
  sendJson(res, statusCode, { success: false, error: message });
}

function parseJsonBody(req) {
  return new Promise((resolve, reject) => {
    let body = '';
    req.on('data', chunk => { body += chunk; });
    req.on('end', () => {
      if (!body) return resolve({});
      try {
        resolve(JSON.parse(body));
      } catch (err) {
        reject(new Error('Invalid JSON format'));
      }
    });
    req.on('error', reject);
  });
}

const server = http.createServer(async (req, res) => {
  const parsedUrl = url.parse(req.url, true);
  const pathname = parsedUrl.pathname;
  const method = req.method;

  // CORS preflight
  if (method === 'OPTIONS') {
    res.writeHead(204, {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'GET, POST, PUT, DELETE, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type, Authorization, x-auth-token'
    });
    res.end();
    return;
  }

  const currentUser = getAuthUser(req);

  try {
    // --- AUTHENTICATION ROUTES ---

    // 1. POST /api/auth/register
    if (method === 'POST' && pathname === '/api/auth/register') {
      const data = await parseJsonBody(req);
      const username = (data.username || '').trim().toLowerCase();
      const password = (data.password || '').trim();
      const name = (data.name || '').trim();
      const email = (data.email || '').trim().toLowerCase();
      const role = data.role === 'organizer' ? 'organizer' : 'attendee';

      if (!username || username.length < 3) {
        return sendError(res, 400, 'Username must be at least 3 characters');
      }
      if (!password || password.length < 4) {
        return sendError(res, 400, 'Password must be at least 4 characters');
      }
      if (!name) return sendError(res, 400, 'Full name cannot be empty');
      if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) {
        return sendError(res, 400, 'Invalid email address format');
      }

      const users = loadUsers();
      if (users.some(u => u.username === username)) {
        return sendError(res, 400, 'Username is already taken');
      }
      if (users.some(u => u.email.toLowerCase() === email)) {
        return sendError(res, 400, 'An account with this email already exists');
      }

      const nextId = users.reduce((max, u) => Math.max(max, u.id), 0) + 1;
      const today = new Date().toISOString().slice(0, 10);
      const newUser = {
        id: nextId,
        username,
        passwordHash: hashPassword(password),
        name,
        email,
        role,
        createdAt: today
      };
      users.push(newUser);
      saveUsers(users);

      // Also ensure participant record exists
      const participants = loadParticipants();
      if (!participants.some(p => p.email.toLowerCase() === email)) {
        const nextPId = participants.reduce((max, p) => Math.max(max, p.id), 2000) + 1;
        participants.push({ id: nextPId, name, email, phone: data.phone || '' });
        saveParticipants(participants);
      }

      // Generate session token
      const token = generateToken();
      const publicUser = { id: newUser.id, username: newUser.username, name: newUser.name, email: newUser.email, role: newUser.role };
      activeSessions.set(token, publicUser);

      return sendJson(res, 201, {
        success: true,
        token,
        user: publicUser
      });
    }

    // 2. POST /api/auth/login
    if (method === 'POST' && pathname === '/api/auth/login') {
      const data = await parseJsonBody(req);
      const username = (data.username || '').trim().toLowerCase();
      const password = (data.password || '').trim();

      if (!username || !password) {
        return sendError(res, 400, 'Username and password are required');
      }

      const users = loadUsers();
      const user = users.find(u => u.username === username);
      if (!user) {
        return sendError(res, 401, 'Invalid username or password');
      }

      if (user.passwordHash !== hashPassword(password)) {
        return sendError(res, 401, 'Invalid username or password');
      }

      const token = generateToken();
      const publicUser = { id: user.id, username: user.username, name: user.name, email: user.email, role: user.role };
      activeSessions.set(token, publicUser);

      return sendJson(res, 200, {
        success: true,
        token,
        user: publicUser
      });
    }

    // 3. GET /api/auth/me
    if (method === 'GET' && pathname === '/api/auth/me') {
      if (!currentUser) {
        return sendError(res, 401, 'Not authenticated');
      }
      return sendJson(res, 200, { success: true, user: currentUser });
    }

    // 4. POST /api/auth/logout
    if (method === 'POST' && pathname === '/api/auth/logout') {
      const authHeader = req.headers['authorization'] || req.headers['x-auth-token'];
      if (authHeader) {
        const token = authHeader.replace(/^Bearer\s+/, '').trim();
        activeSessions.delete(token);
      }
      return sendJson(res, 200, { success: true, message: 'Logged out successfully' });
    }

    // --- APPLICATION DATA ROUTES ---

    // 5. GET /api/stats (Role & Ownership Scoped)
    if (method === 'GET' && pathname === '/api/stats') {
      const allEvents = loadEvents();
      const allRegistrations = loadRegistrations();
      const allExpenses = loadExpenses();
      const allParticipants = loadParticipants();

      if (currentUser && currentUser.role === 'organizer') {
        // Organizer sees stats for events they created (or all if admin)
        const isSuperAdmin = currentUser.username === 'admin';
        const myEvents = isSuperAdmin
          ? allEvents
          : allEvents.filter(e => e.createdBy === currentUser.username);

        const myEventIds = new Set(myEvents.map(e => e.id));
        const myRegistrations = allRegistrations.filter(r => myEventIds.has(r.eventId));
        const myExpenses = allExpenses.filter(e => myEventIds.has(e.eventId));

        let totalRevenue = 0;
        for (const r of myRegistrations) {
          const ev = myEvents.find(e => e.id === r.eventId);
          if (ev) totalRevenue += ev.registrationFee;
        }

        const totalExpenses = myExpenses.reduce((sum, e) => sum + e.amount, 0);
        const totalAttended = myRegistrations.filter(r => r.attended).length;
        const attendanceRate = myRegistrations.length > 0
          ? ((totalAttended / myRegistrations.length) * 100).toFixed(1)
          : '0.0';

        return sendJson(res, 200, {
          success: true,
          mode: 'organizer',
          stats: {
            isOrganizer: true,
            myEventsCount: myEvents.length,
            activeEvents: myEvents.filter(e => e.status === 'Active').length,
            totalRegistrations: myRegistrations.length,
            totalAttended,
            attendanceRate,
            totalRevenue: totalRevenue.toFixed(2),
            totalExpenses: totalExpenses.toFixed(2),
            netBalance: (totalRevenue - totalExpenses).toFixed(2),
            scopeLabel: isSuperAdmin ? 'All Campus Events (Admin Overview)' : `Events posted by @${currentUser.username}`
          }
        });
      } else {
        // Attendee or Guest stats
        let myRegistrationsCount = 0;
        let myAttendedCount = 0;

        if (currentUser) {
          const participant = allParticipants.find(p => p.email.toLowerCase() === currentUser.email.toLowerCase());
          if (participant) {
            const userRegs = allRegistrations.filter(r => r.participantId === participant.id);
            myRegistrationsCount = userRegs.length;
            myAttendedCount = userRegs.filter(r => r.attended).length;
          }
        }

        const activeCampusEvents = allEvents.filter(e => e.status === 'Active').length;

        return sendJson(res, 200, {
          success: true,
          mode: 'attendee',
          stats: {
            isOrganizer: false,
            availableEvents: activeCampusEvents,
            totalEvents: allEvents.length,
            myRegistrations: myRegistrationsCount,
            myAttended: myAttendedCount,
            scopeLabel: currentUser ? `Attendee Profile: ${currentUser.name}` : 'Campus Events Directory'
          }
        });
      }
    }

    // 6. GET /api/events (Stats & Financials ONLY visible to the one who posted it or admin)
    if (method === 'GET' && pathname === '/api/events') {
      const events = loadEvents();
      const registrations = loadRegistrations();
      const expenses = loadExpenses();

      const enriched = events.map(ev => {
        const evRegs = registrations.filter(r => r.eventId === ev.id);
        const registeredCount = evRegs.length;
        const seatsLeft = Math.max(0, ev.capacity - registeredCount);

        // Check ownership
        const isOwner = currentUser && (
          currentUser.username === ev.createdBy ||
          currentUser.username === 'admin'
        );

        if (isOwner) {
          // Event poster sees complete attendance & financial stats
          const evExps = expenses.filter(e => e.eventId === ev.id);
          const attendedCount = evRegs.filter(r => r.attended).length;
          const totalExp = evExps.reduce((sum, e) => sum + e.amount, 0);
          const revenue = registeredCount * ev.registrationFee;
          const attRate = registeredCount > 0 ? ((attendedCount / registeredCount) * 100).toFixed(1) : '0.0';

          return {
            ...ev,
            isOwner: true,
            registeredCount,
            seatsLeft,
            attendedCount,
            attendanceRate: attRate,
            totalExpenses: totalExp.toFixed(2),
            revenue: revenue.toFixed(2),
            netBalance: (revenue - totalExp).toFixed(2)
          };
        } else {
          // Non-owners (attendees or other organizers) DO NOT see secret financials/attendance breakdown
          return {
            id: ev.id,
            title: ev.title,
            date: ev.date,
            venue: ev.venue,
            capacity: ev.capacity,
            registrationFee: ev.registrationFee,
            status: ev.status,
            createdBy: ev.createdBy,
            seatsLeft,
            isOwner: false,
            // Hidden from non-posters:
            registeredCount: null,
            attendedCount: null,
            attendanceRate: null,
            totalExpenses: null,
            revenue: null,
            netBalance: null
          };
        }
      });

      return sendJson(res, 200, { success: true, events: enriched });
    }

    // 7. POST /api/events (Only Organizer can create event)
    if (method === 'POST' && pathname === '/api/events') {
      if (!currentUser) {
        return sendError(res, 401, 'Please log in to post an event');
      }
      if (currentUser.role !== 'organizer') {
        return sendError(res, 403, 'Permission denied. Only event organizers can create campus events.');
      }

      const data = await parseJsonBody(req);
      if (!data.title || !data.title.trim()) return sendError(res, 400, 'Title cannot be empty');
      if (!data.date || !/^\d{4}-\d{2}-\d{2}$/.test(data.date)) return sendError(res, 400, 'Date must be YYYY-MM-DD');
      if (!data.venue || !data.venue.trim()) return sendError(res, 400, 'Venue cannot be empty');
      const capacity = parseInt(data.capacity, 10);
      if (isNaN(capacity) || capacity <= 0) return sendError(res, 400, 'Capacity must be greater than 0');
      const fee = parseFloat(data.registrationFee) || 0;
      if (fee < 0) return sendError(res, 400, 'Registration fee cannot be negative');

      const events = loadEvents();
      const nextId = events.reduce((max, e) => Math.max(max, e.id), 1000) + 1;
      const newEvent = {
        id: nextId,
        title: data.title.trim(),
        date: data.date.trim(),
        venue: data.venue.trim(),
        capacity,
        registrationFee: fee,
        status: 'Active',
        createdBy: currentUser.username
      };
      events.push(newEvent);
      saveEvents(events);
      return sendJson(res, 201, { success: true, event: newEvent });
    }

    // 8. PUT /api/events/:id or DELETE /api/events/:id (Only event creator or admin)
    const eventMatch = pathname.match(/^\/api\/events\/(\d+)$/);
    if (eventMatch) {
      const eventId = parseInt(eventMatch[1], 10);
      const events = loadEvents();
      const evIndex = events.findIndex(e => e.id === eventId);
      if (evIndex === -1) return sendError(res, 404, 'Event not found');

      const ev = events[evIndex];
      const isOwner = currentUser && (currentUser.username === ev.createdBy || currentUser.username === 'admin');

      if (!isOwner) {
        return sendError(res, 403, 'Forbidden: You can only modify events you created');
      }

      if (method === 'PUT') {
        const data = await parseJsonBody(req);
        if (data.title != null) events[evIndex].title = data.title.trim();
        if (data.date != null) events[evIndex].date = data.date.trim();
        if (data.venue != null) events[evIndex].venue = data.venue.trim();
        if (data.capacity != null) events[evIndex].capacity = parseInt(data.capacity, 10);
        if (data.registrationFee != null) events[evIndex].registrationFee = parseFloat(data.registrationFee) || 0;
        if (data.status != null) events[evIndex].status = data.status;
        saveEvents(events);
        return sendJson(res, 200, { success: true, event: events[evIndex] });
      }

      if (method === 'DELETE') {
        events[evIndex].status = 'Cancelled';
        saveEvents(events);
        return sendJson(res, 200, { success: true, message: 'Event status updated to Cancelled' });
      }
    }

    // 9. GET /api/registrations (Scoped to Role: Attendee sees own tickets; Organizer sees own events)
    if (method === 'GET' && pathname === '/api/registrations') {
      const eventId = parsedUrl.query.eventId ? parseInt(parsedUrl.query.eventId, 10) : null;
      let registrations = loadRegistrations();
      const participants = loadParticipants();
      const events = loadEvents();

      if (currentUser && currentUser.role === 'attendee') {
        // Attendee: filter to registrations belonging to this user's email
        const userParticipant = participants.find(p => p.email.toLowerCase() === currentUser.email.toLowerCase());
        if (!userParticipant) {
          registrations = [];
        } else {
          registrations = registrations.filter(r => r.participantId === userParticipant.id);
        }
      } else if (currentUser && currentUser.role === 'organizer') {
        const isSuperAdmin = currentUser.username === 'admin';
        if (!isSuperAdmin) {
          const myEventIds = new Set(events.filter(e => e.createdBy === currentUser.username).map(e => e.id));
          registrations = registrations.filter(r => myEventIds.has(r.eventId));
        }
        if (eventId) {
          registrations = registrations.filter(r => r.eventId === eventId);
        }
      } else {
        // Unauthenticated guest sees no sensitive participant list
        registrations = [];
      }

      const enriched = registrations.map(r => {
        const p = participants.find(part => part.id === r.participantId);
        const ev = events.find(e => e.id === r.eventId);
        return {
          ...r,
          participantName: p ? p.name : 'Unknown',
          email: p ? p.email : '',
          phone: p ? p.phone : '',
          eventTitle: ev ? ev.title : 'Unknown Event',
          eventStatus: ev ? ev.status : 'Active'
        };
      });

      return sendJson(res, 200, { success: true, registrations: enriched });
    }

    // 10. POST /api/registrations (Register Participant)
    if (method === 'POST' && pathname === '/api/registrations') {
      const data = await parseJsonBody(req);
      const eventId = parseInt(data.eventId, 10);
      if (!eventId) return sendError(res, 400, 'Valid Event ID is required');

      const events = loadEvents();
      const ev = events.find(e => e.id === eventId);
      if (!ev) return sendError(res, 404, 'Event not found');
      if (ev.status === 'Cancelled') return sendError(res, 400, 'Cannot register for a cancelled event');

      const name = (data.name || (currentUser ? currentUser.name : '')).trim();
      const email = (data.email || (currentUser ? currentUser.email : '')).trim().toLowerCase();
      const phone = (data.phone || '').trim();

      if (!name) return sendError(res, 400, 'Participant name cannot be empty');
      if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) return sendError(res, 400, 'Invalid email address format');
      if (!/^\+?[0-9\s\-]{10,14}$/.test(phone)) return sendError(res, 400, 'Phone must be at least 10 digits');

      const registrations = loadRegistrations();
      const activeCount = registrations.filter(r => r.eventId === eventId).length;
      if (activeCount >= ev.capacity) {
        return sendError(res, 400, `Event capacity is full (${activeCount}/${ev.capacity})`);
      }

      const participants = loadParticipants();
      let participant = participants.find(p => p.email.toLowerCase() === email);
      if (!participant) {
        const nextPId = participants.reduce((max, p) => Math.max(max, p.id), 2000) + 1;
        participant = { id: nextPId, name, email, phone };
        participants.push(participant);
        saveParticipants(participants);
      }

      const isAlreadyRegistered = registrations.some(
        r => r.eventId === eventId && r.participantId === participant.id
      );
      if (isAlreadyRegistered) {
        return sendError(res, 400, `Participant '${participant.name}' is already registered for this event`);
      }

      const nextRId = registrations.reduce((max, r) => Math.max(max, r.id), 5000) + 1;
      const today = new Date().toISOString().slice(0, 10);
      const newReg = {
        id: nextRId,
        eventId,
        participantId: participant.id,
        attended: false,
        registeredOn: today
      };
      registrations.push(newReg);
      saveRegistrations(registrations);

      return sendJson(res, 201, {
        success: true,
        registration: {
          ...newReg,
          participantName: participant.name,
          email: participant.email,
          phone: participant.phone,
          eventTitle: ev.title
        }
      });
    }

    // 11. Toggle Attendance (Only event owner can mark check-in)
    const attendanceMatch = pathname.match(/^\/api\/registrations\/(\d+)\/attendance$/);
    if (method === 'POST' && attendanceMatch) {
      if (!currentUser) return sendError(res, 401, 'Login required');
      const regId = parseInt(attendanceMatch[1], 10);
      const data = await parseJsonBody(req);
      const registrations = loadRegistrations();
      const reg = registrations.find(r => r.id === regId);
      if (!reg) return sendError(res, 404, 'Registration not found');

      const events = loadEvents();
      const ev = events.find(e => e.id === reg.eventId);
      const isOwner = ev && (currentUser.username === ev.createdBy || currentUser.username === 'admin');
      if (!isOwner) {
        return sendError(res, 403, 'Forbidden: You can only take attendance for events you created');
      }

      reg.attended = data.attended !== undefined ? Boolean(data.attended) : !reg.attended;
      saveRegistrations(registrations);
      return sendJson(res, 200, { success: true, attended: reg.attended });
    }

    // 12. Cancel Registration
    const regDeleteMatch = pathname.match(/^\/api\/registrations\/(\d+)$/);
    if (method === 'DELETE' && regDeleteMatch) {
      const regId = parseInt(regDeleteMatch[1], 10);
      let registrations = loadRegistrations();
      const idx = registrations.findIndex(r => r.id === regId);
      if (idx === -1) return sendError(res, 404, 'Registration not found');

      const reg = registrations[idx];
      const events = loadEvents();
      const ev = events.find(e => e.id === reg.eventId);
      const participants = loadParticipants();
      const p = participants.find(part => part.id === reg.participantId);

      const isOwner = ev && (currentUser.username === ev.createdBy || currentUser.username === 'admin');
      const isMyOwnTicket = p && currentUser && (p.email.toLowerCase() === currentUser.email.toLowerCase());

      if (!isOwner && !isMyOwnTicket) {
        return sendError(res, 403, 'Forbidden: You cannot cancel this registration');
      }

      registrations.splice(idx, 1);
      saveRegistrations(registrations);
      return sendJson(res, 200, { success: true, message: 'Registration cancelled' });
    }

    // 13. GET /api/expenses (Only events created by logged-in organizer)
    if (method === 'GET' && pathname === '/api/expenses') {
      if (!currentUser || currentUser.role !== 'organizer') {
        return sendJson(res, 200, { success: true, expenses: [] });
      }

      const isSuperAdmin = currentUser.username === 'admin';
      const events = loadEvents();
      const myEvents = isSuperAdmin
        ? events
        : events.filter(e => e.createdBy === currentUser.username);
      const myEventIds = new Set(myEvents.map(e => e.id));

      const eventIdFilter = parsedUrl.query.eventId ? parseInt(parsedUrl.query.eventId, 10) : null;
      let expenses = loadExpenses().filter(e => myEventIds.has(e.eventId));
      if (eventIdFilter) {
        expenses = expenses.filter(e => e.eventId === eventIdFilter);
      }

      const enriched = expenses.map(exp => {
        const ev = events.find(e => e.id === exp.eventId);
        return {
          ...exp,
          eventTitle: ev ? ev.title : 'Unknown Event'
        };
      });
      return sendJson(res, 200, { success: true, expenses: enriched });
    }

    // 14. POST /api/expenses (Only event creator can log expenses)
    if (method === 'POST' && pathname === '/api/expenses') {
      if (!currentUser || currentUser.role !== 'organizer') {
        return sendError(res, 403, 'Only event organizers can record expenses');
      }

      const data = await parseJsonBody(req);
      const eventId = parseInt(data.eventId, 10);
      const events = loadEvents();
      const ev = events.find(e => e.id === eventId);
      if (!ev) return sendError(res, 404, 'Event not found');

      const isOwner = currentUser.username === ev.createdBy || currentUser.username === 'admin';
      if (!isOwner) {
        return sendError(res, 403, 'Forbidden: You can only record expenses for events you created');
      }

      const category = (data.category || '').trim();
      const description = (data.description || '').trim();
      const amount = parseFloat(data.amount);
      if (!category) return sendError(res, 400, 'Category cannot be empty');
      if (isNaN(amount) || amount < 0) return sendError(res, 400, 'Amount must be non-negative');

      const today = new Date().toISOString().slice(0, 10);
      const expenseDate = data.expenseDate && /^\d{4}-\d{2}-\d{2}$/.test(data.expenseDate)
        ? data.expenseDate
        : today;

      const expenses = loadExpenses();
      const nextId = expenses.reduce((max, e) => Math.max(max, e.id), 8000) + 1;
      const newExp = {
        id: nextId,
        eventId,
        category,
        description,
        amount,
        expenseDate
      };
      expenses.push(newExp);
      saveExpenses(expenses);

      return sendJson(res, 201, { success: true, expense: newExp });
    }

    // 15. DELETE /api/expenses/:id
    const expDeleteMatch = pathname.match(/^\/api\/expenses\/(\d+)$/);
    if (method === 'DELETE' && expDeleteMatch) {
      if (!currentUser || currentUser.role !== 'organizer') {
        return sendError(res, 403, 'Forbidden');
      }

      const expId = parseInt(expDeleteMatch[1], 10);
      let expenses = loadExpenses();
      const idx = expenses.findIndex(e => e.id === expId);
      if (idx === -1) return sendError(res, 404, 'Expense not found');

      const exp = expenses[idx];
      const events = loadEvents();
      const ev = events.find(e => e.id === exp.eventId);
      const isOwner = ev && (currentUser.username === ev.createdBy || currentUser.username === 'admin');
      if (!isOwner) {
        return sendError(res, 403, 'Forbidden: You can only delete expenses for events you created');
      }

      expenses.splice(idx, 1);
      saveExpenses(expenses);
      return sendJson(res, 200, { success: true, message: 'Expense deleted' });
    }

    // 16. GET /api/export (Only for event creator)
    if (method === 'GET' && pathname === '/api/export') {
      if (!currentUser || currentUser.role !== 'organizer') {
        return sendError(res, 403, 'Only organizers can export reports');
      }

      const eventId = parsedUrl.query.eventId ? parseInt(parsedUrl.query.eventId, 10) : null;
      const isSuperAdmin = currentUser.username === 'admin';
      const events = loadEvents();
      const myEvents = isSuperAdmin ? events : events.filter(e => e.createdBy === currentUser.username);
      const registrations = loadRegistrations();
      const participants = loadParticipants();
      const expenses = loadExpenses();

      if (eventId) {
        const ev = myEvents.find(e => e.id === eventId);
        if (!ev) return sendError(res, 404, 'Event not found or not owned by you');
        const evRegs = registrations.filter(r => r.eventId === eventId);
        const evExps = expenses.filter(e => e.eventId === eventId);

        let csv = `Event Report: ${ev.title}\n`;
        csv += `Event ID,${ev.id}\nDate,${ev.date}\nVenue,${escapeCsvField(ev.venue)}\nCapacity,${ev.capacity}\nFee,${ev.registrationFee.toFixed(2)}\nOrganizer,${ev.createdBy}\n\n`;
        csv += `PARTICIPANTS\nReg ID,Name,Email,Phone,Attended,Registered On\n`;
        for (const r of evRegs) {
          const p = participants.find(part => part.id === r.participantId);
          csv += `${r.id},${escapeCsvField(p ? p.name : '')},${escapeCsvField(p ? p.email : '')},${escapeCsvField(p ? p.phone : '')},${r.attended ? 'YES' : 'NO'},${r.registeredOn}\n`;
        }
        csv += `\nEXPENSES\nExp ID,Category,Description,Amount,Date\n`;
        for (const exp of evExps) {
          csv += `${exp.id},${escapeCsvField(exp.category)},${escapeCsvField(exp.description)},${exp.amount.toFixed(2)},${exp.expenseDate}\n`;
        }

        res.writeHead(200, {
          'Content-Type': 'text/csv; charset=utf-8',
          'Content-Disposition': `attachment; filename="event_${eventId}_report.csv"`
        });
        return res.end(csv);
      } else {
        let csv = `Event ID,Title,Date,Venue,Capacity,Fee,Status,Registered,Seats Left,Attended,Attendance Rate %,Revenue,Expenses,Net Balance\n`;
        for (const ev of myEvents) {
          const evRegs = registrations.filter(r => r.eventId === ev.id);
          const evExps = expenses.filter(e => e.eventId === ev.id);
          const registered = evRegs.length;
          const attended = evRegs.filter(r => r.attended).length;
          const rate = registered > 0 ? ((attended / registered) * 100).toFixed(1) : '0.0';
          const rev = registered * ev.registrationFee;
          const exp = evExps.reduce((s, x) => s + x.amount, 0);
          csv += `${ev.id},${escapeCsvField(ev.title)},${ev.date},${escapeCsvField(ev.venue)},${ev.capacity},${ev.registrationFee.toFixed(2)},${ev.status},${registered},${Math.max(0, ev.capacity - registered)},${attended},${rate}%,${rev.toFixed(2)},${exp.toFixed(2)},${(rev - exp).toFixed(2)}\n`;
        }

        res.writeHead(200, {
          'Content-Type': 'text/csv; charset=utf-8',
          'Content-Disposition': `attachment; filename="my_events_report.csv"`
        });
        return res.end(csv);
      }
    }

    // --- STATIC FILES ROUTING ---
    let safePath = path.normalize(pathname).replace(/^(\.\.[\/\\])+/, '');
    if (safePath === '/' || safePath === '\\') safePath = '/index.html';
    const filePath = path.join(PUBLIC_DIR, safePath);

    if (fs.existsSync(filePath) && fs.statSync(filePath).isFile()) {
      const ext = path.extname(filePath).toLowerCase();
      const mimeTypes = {
        '.html': 'text/html; charset=utf-8',
        '.css': 'text/css; charset=utf-8',
        '.js': 'application/javascript; charset=utf-8',
        '.json': 'application/json',
        '.png': 'image/png',
        '.jpg': 'image/jpeg',
        '.svg': 'image/svg+xml',
        '.ico': 'image/x-icon'
      };
      const contentType = mimeTypes[ext] || 'application/octet-stream';
      res.writeHead(200, { 'Content-Type': contentType });
      fs.createReadStream(filePath).pipe(res);
      return;
    }

    // 404 fallback
    sendError(res, 404, 'Endpoint or resource not found');
  } catch (err) {
    console.error('Server error:', err);
    sendError(res, 500, 'Internal Server Error: ' + err.message);
  }
});

server.listen(PORT, () => {
  console.log(`=======================================================`);
  console.log(`  EventFlow Web Application running at:`);
  console.log(`  http://localhost:${PORT}`);
  console.log(`  Data Directory: ${DATA_DIR}`);
  console.log(`=======================================================`);
});
