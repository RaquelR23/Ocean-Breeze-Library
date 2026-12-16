// All data lives in the C++ backend (server.cpp). This file only draws the UI and calls the API.
const STATUSES = ["Want to Read", "Currently Reading", "Completed"];
const VIEWS = {
  all: { title: "All Books" },
  reading: { title: "Currently Reading", status: "Currently Reading" },
  want: { title: "Want to Read", status: "Want to Read" },
  completed: { title: "Completed", status: "Completed" },
  list: { title: "Reading List" }
};

let books = [];
let summary = { readingList: [], genres: [], nextId: 1 };
let currentView = "all";
let editingId = null;
let requestNumber = 0;
let toastTimer;

const $ = id => document.getElementById(id);

function escapeHtml(value) {
  return String(value).replace(/[&<>"']/g, char => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[char]);
}

function toast(message, isError = false) {
  // An open <dialog> sits above the page, so put the message inside it
  const el = $("toast");
  (document.querySelector("dialog[open]") || document.body).appendChild(el);
  el.textContent = message;
  el.classList.toggle("error", isError);
  el.classList.remove("hidden");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.add("hidden"), 3500);
}

async function api(path, method = "GET", body) {
  let response;
  try {
    response = await fetch("/api" + path, {
      method,
      headers: method === "GET" ? {} : { "Content-Type": "application/json" },
      body: method === "GET" ? undefined : JSON.stringify(body ?? {})
    });
  } catch {
    throw new Error("Can't reach the C++ server. Is library_server running?");
  }
  const data = await response.json().catch(() => null);
  if (!response.ok || data === null) throw new Error(data?.error || `Request failed (${response.status})`);
  return data;
}

async function refresh() {
  const mine = ++requestNumber;
  try {
    const query = encodeURIComponent($("search-input").value.trim());
    const [newBooks, newSummary] = await Promise.all([api("/books?q=" + query), api("/summary")]);
    if (mine !== requestNumber) return; // a newer search has started
    books = newBooks;
    summary = newSummary;
    render();
  } catch (error) {
    toast(error.message, true);
  }
}

function visibleBooks() {
  const genre = $("genre-filter").value;
  const sort = $("sort-select").value;
  let result = books.filter(b => !genre || b.genre === genre);
  if (currentView === "list") {
    const queue = summary.readingList;
    result = result.filter(b => queue.includes(b.id));
    if (sort === "recent") return result.sort((a, b) => queue.indexOf(a.id) - queue.indexOf(b.id));
  } else if (VIEWS[currentView].status) {
    result = result.filter(b => b.status === VIEWS[currentView].status);
  }
  if (sort === "title") result.sort((a, b) => a.title.localeCompare(b.title));
  if (sort === "author") result.sort((a, b) => a.author.localeCompare(b.author));
  if (sort === "recent") result.reverse();
  return result;
}

function render() {
  $("stat-total").textContent = $("nav-total").textContent = summary.total;
  $("stat-reading").textContent = summary.reading;
  $("stat-completed").textContent = summary.completed;
  $("stat-want").textContent = summary.want;
  $("nav-list").textContent = summary.readingList.length;
  $("section-title").textContent = VIEWS[currentView].title;
  document.querySelector('#sort-select option[value="recent"]').textContent = currentView === "list" ? "Queue order" : "Recently added";

  const select = $("genre-filter");
  const current = select.value;
  select.innerHTML = '<option value="">All genres</option>' + summary.genres.map(g => `<option value="${escapeHtml(g)}">${escapeHtml(g)}</option>`).join("");
  select.value = summary.genres.includes(current) ? current : "";

  const results = visibleBooks();
  $("book-grid").innerHTML = results.map(book => `
    <article class="book-card" data-id="${book.id}">
      <div class="cover-wrap">
        <span class="cover-placeholder">${escapeHtml(Array.from(book.title)[0].toUpperCase())}</span>
        ${/^https?:\/\//i.test(book.cover) ? `<img src="${escapeHtml(book.cover)}" alt="Cover of ${escapeHtml(book.title)}" style="position:absolute;inset:0">` : ""}
        <span class="status-pill">${escapeHtml(book.status)}</span>
      </div>
      <div class="book-info">
        <div class="book-genre">${escapeHtml(book.genre)} · #${book.id}</div>
        <h3 class="book-title">${escapeHtml(book.title)}</h3>
        <p class="book-author">by ${escapeHtml(book.author)}</p>
        <div class="card-actions">
          <button data-action="edit">Edit</button>
          <button data-action="status">Change status</button>
          <button data-action="list">${summary.readingList.includes(book.id) ? "− Reading list" : "＋ Reading list"}</button>
          <button data-action="similar">Similar</button>
          <button data-action="delete" class="delete-button">Delete</button>
        </div>
      </div>
    </article>`).join("");
  document.querySelectorAll("#book-grid img").forEach(img => img.addEventListener("error", () => img.remove()));
  $("empty-state").classList.toggle("hidden", results.length !== 0);
  $("book-grid").classList.toggle("hidden", results.length === 0);
}

function openDialog(book = null) {
  $("book-form").reset();
  editingId = book ? book.id : null;
  $("dialog-title").textContent = book ? "Edit book" : "Add a book";
  $("book-id").value = book ? book.id : summary.nextId;
  $("book-id").disabled = !!book;
  $("book-title").value = book ? book.title : "";
  $("book-author").value = book ? book.author : "";
  $("book-genre").value = book ? book.genre : "";
  $("book-status").value = book && STATUSES.includes(book.status) ? book.status : STATUSES[0];
  $("book-cover").value = book ? book.cover : "";
  $("book-dialog").showModal();
}

async function showSimilar(book) {
  const similar = await api(`/books/${book.id}/recommendations`);
  $("rec-title").textContent = `Similar to ${book.title}`;
  $("rec-list").innerHTML = similar.length
    ? similar.map(b => `<div class="rec-item"><strong>${escapeHtml(b.title)}</strong><span>by ${escapeHtml(b.author)} · ${escapeHtml(b.genre)} · ${escapeHtml(b.status)}</span></div>`).join("")
    : '<p class="rec-empty">There are no similar books to recommend yet. Add more books in this genre.</p>';
  $("rec-dialog").showModal();
}

$("book-grid").addEventListener("click", async event => {
  const button = event.target.closest("button[data-action]");
  if (!button) return;
  const id = Number(button.closest(".book-card").dataset.id);
  const book = books.find(b => b.id === id);
  if (!book) return;
  try {
    switch (button.dataset.action) {
      case "edit": return openDialog(book);
      case "similar": return await showSimilar(book);
      case "status":
        await api(`/books/${id}/status`, "PATCH", { status: STATUSES[(STATUSES.indexOf(book.status) + 1) % 3] });
        break;
      case "list":
        await api(`/reading-list/${id}`, summary.readingList.includes(id) ? "DELETE" : "POST");
        break;
      case "delete":
        if (!confirm(`Delete "${book.title}" from your library?`)) return;
        await api(`/books/${id}`, "DELETE");
        break;
    }
  } catch (error) {
    toast(error.message, true);
  }
  refresh();
});

$("book-form").addEventListener("submit", async event => {
  event.preventDefault();
  const book = {
    id: Number($("book-id").value),
    title: $("book-title").value,
    author: $("book-author").value,
    genre: $("book-genre").value,
    status: $("book-status").value,
    cover: $("book-cover").value
  };
  try {
    if (editingId !== null) await api(`/books/${editingId}`, "PUT", book);
    else await api("/books", "POST", book);
    $("book-dialog").close();
    toast("Book saved.");
    refresh();
  } catch (error) {
    toast(error.message, true);
  }
});

$("undo-button").addEventListener("click", async () => {
  try {
    toast((await api("/undo", "POST")).message);
  } catch (error) {
    toast(error.message, true);
  }
  refresh();
});

$("open-add").addEventListener("click", () => openDialog());
$("empty-add").addEventListener("click", () => openDialog());
$("close-dialog").addEventListener("click", () => $("book-dialog").close());
$("cancel-dialog").addEventListener("click", () => $("book-dialog").close());
$("close-rec").addEventListener("click", () => $("rec-dialog").close());
$("search-input").addEventListener("input", refresh);
$("genre-filter").addEventListener("change", render);
$("sort-select").addEventListener("change", render);
document.querySelectorAll(".nav-link").forEach(button => button.addEventListener("click", () => {
  currentView = button.dataset.view;
  document.querySelectorAll(".nav-link").forEach(item => item.classList.toggle("active", item === button));
  render();
}));

refresh();
