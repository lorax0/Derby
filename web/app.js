import createDerby from "./derby.js";
import { Chart } from "./chart.js";

const $ = (id) => document.getElementById(id);
const form = $("setup");
const mapCanvas = $("map");
const map = mapCanvas.getContext("2d");
const chart = new Chart($("chart"));
const playButton = $("play");

const derby = await createDerby();

let model = null;
let playing = false;
let timer = 0;

const percent = (share) => `${(share * 100).toFixed(1)}%`;

function settings() {
  const data = new FormData(form);
  return {
    lattice: data.get("model") === "lattice",
    fans: Number(data.get("fans")),
    legia: Number(data.get("legia")) / 100,
    radius: Number(data.get("radius")),
    tolerance: Number(data.get("tolerance")) / 100,
    square: data.get("metric") === "square",
    warsaw: data.get("map") === "warsaw",
    pull: Number(data.get("pull")) / 100,
    vacancy: Number(data.get("vacancy")) / 100,
    cellRadius: Number(data.get("cellRadius")),
    seed: Math.max(0, Math.min(4294967295, Math.floor(Number(data.get("seed")) || 0))),
    speed: Number(data.get("speed")),
    showUnhappy: data.get("showUnhappy") === "on",
  };
}

const linked = {
  continuous: ["model", "tolerance", "legia", "fans", "radius", "metric", "map", "pull", "seed"],
  lattice: ["model", "tolerance", "legia", "vacancy", "cellRadius", "seed"],
};

function readLink() {
  const params = new URLSearchParams(location.search);
  for (const name of new Set([...linked.continuous, ...linked.lattice])) {
    const value = params.get(name);
    const field = form.elements[name];
    if (value === null || !field) continue;
    if (field.tagName === "SELECT") {
      if ([...field.options].some((option) => option.value === value)) field.value = value;
    } else if (/^\d+(\.\d+)?$/.test(value)) {
      const min = Number(field.min);
      const max = Number(field.max);
      field.value = String(Math.min(max, Math.max(min, Number(value))));
    }
  }
}

function writeLink() {
  const params = new URLSearchParams();
  const names = settings().lattice ? linked.lattice : linked.continuous;
  for (const name of names) params.set(name, form.elements[name].value);
  history.replaceState(null, "", `${location.pathname}?${params}`);
}

function showSettings() {
  const s = settings();
  form.elements.toleranceOut.value = `${Math.round(s.tolerance * 100)}%`;
  form.elements.fansOut.value = s.fans;
  form.elements.legiaOut.value = `${Math.round(s.legia * 100)}%`;
  form.elements.radiusOut.value = s.radius;
  form.elements.speedOut.value = `${s.speed} years/s`;
  form.elements.pullOut.value = `${Math.round(s.pull * 100)}%`;
  form.elements.vacancyOut.value = `${Math.round(s.vacancy * 100)}%`;
  form.elements.cellRadiusOut.value = s.cellRadius;
  const show = (selector, visible) => {
    for (const element of document.querySelectorAll(selector)) element.hidden = !visible;
  };
  show(".continuous-only", !s.lattice);
  show(".lattice-only", s.lattice);
  show(".warsaw-only", !s.lattice && s.warsaw);
  $("legend-unhappy").hidden = !s.showUnhappy;
}

function prepareCanvas() {
  const ratio = window.devicePixelRatio || 1;
  const width = mapCanvas.clientWidth || 720;
  if (mapCanvas.width !== Math.round(width * ratio)) {
    mapCanvas.width = Math.round(width * ratio);
    mapCanvas.height = Math.round(width * ratio);
  }
  const styles = getComputedStyle(document.documentElement);
  const colour = (name) => styles.getPropertyValue(name);
  map.fillStyle = colour("--map");
  map.fillRect(0, 0, mapCanvas.width, mapCanvas.width);
  return { ratio, pixels: mapCanvas.width, colour };
}

function drawLattice() {
  const { pixels, colour } = prepareCanvas();
  const width = model.width();
  const cell = pixels / width;
  const cells = model.cells();
  const colours = [null, colour("--legia"), colour("--polonia")];
  for (const club of [1, 2]) {
    map.fillStyle = colours[club];
    map.beginPath();
    for (let i = 0; i < cells.length; i++) {
      if ((cells[i] & 3) !== club) continue;
      const x = (i % width) * cell;
      const y = Math.floor(i / width) * cell;
      map.rect(Math.floor(x), Math.floor(y), Math.ceil(cell), Math.ceil(cell));
    }
    map.fill();
  }
  if (settings().showUnhappy) {
    map.strokeStyle = colour("--unhappy");
    map.lineWidth = Math.max(1, cell * 0.18);
    const inset = map.lineWidth / 2;
    map.beginPath();
    for (let i = 0; i < cells.length; i++) {
      if (!(cells[i] & 4)) continue;
      map.rect(
        (i % width) * cell + inset,
        Math.floor(i / width) * cell + inset,
        cell - 2 * inset,
        cell - 2 * inset,
      );
    }
    map.stroke();
  }
}

function drawCity() {
  const { ratio, pixels, colour } = prepareCanvas();
  const scale = pixels / model.size();
  const colours = [colour("--legia"), colour("--polonia")];
  const dot = Math.max(1.5 * ratio, Math.min(0.45 * scale, 6 * ratio));

  const terrain = model.terrain();
  if (terrain.river) {
    const course = terrain.river;
    const half = terrain.halfWidth * scale;
    map.fillStyle = colour("--river");
    map.beginPath();
    course.forEach((p, i) => {
      if (i === 0) map.moveTo(p.x * scale - half, p.y * scale);
      else map.lineTo(p.x * scale - half, p.y * scale);
    });
    for (let i = course.length - 1; i >= 0; i--) {
      map.lineTo(course[i].x * scale + half, course[i].y * scale);
    }
    map.closePath();
    map.fill();
  }

  const fans = model.fans();
  for (const club of [0, 1]) {
    map.fillStyle = colours[club];
    map.beginPath();
    for (let i = 0; i < fans.length; i += 4) {
      if (fans[i + 2] !== club) continue;
      const x = fans[i] * scale;
      const y = fans[i + 1] * scale;
      map.moveTo(x + dot, y);
      map.arc(x, y, dot, 0, 2 * Math.PI);
    }
    map.fill();
  }

  if (settings().showUnhappy) {
    map.strokeStyle = colour("--unhappy");
    map.lineWidth = Math.max(1, dot * 0.45);
    map.beginPath();
    for (let i = 0; i < fans.length; i += 4) {
      if (fans[i + 3] !== 1) continue;
      const x = fans[i] * scale;
      const y = fans[i + 1] * scale;
      map.moveTo(x + dot * 1.7, y);
      map.arc(x, y, dot * 1.7, 0, 2 * Math.PI);
    }
    map.stroke();
  }
  for (const stadium of terrain.stadiums) {
    const x = stadium.x * scale;
    const y = stadium.y * scale;
    const ring = Math.max(7 * ratio, dot * 3);
    map.fillStyle = colour("--map");
    map.beginPath();
    map.arc(x, y, ring + 2 * ratio, 0, 2 * Math.PI);
    map.fill();
    map.strokeStyle = colours[stadium.club];
    map.lineWidth = 2.5 * ratio;
    map.beginPath();
    map.arc(x, y, ring, 0, 2 * Math.PI);
    map.stroke();
    map.fillStyle = colours[stadium.club];
    map.beginPath();
    map.arc(x, y, ring / 3, 0, 2 * Math.PI);
    map.fill();
  }
}

function draw() {
  if (model instanceof derby.Lattice) drawLattice();
  else drawCity();
}

function report(moved) {
  const stats = model.stats();
  $("year").textContent = stats.year;
  $("unhappy").textContent = stats.unhappy;
  $("segregation").textContent = percent(stats.segregation);
  chart.push(stats);

  const status = $("status");
  if (stats.unhappy === 0) {
    status.textContent =
      stats.year === 0
        ? "Everybody is happy already. Raise the tolerance to see fans move."
        : `Year ${stats.year}: everybody is happy, nobody moves any more.`;
  } else if (moved === undefined) {
    status.textContent = `A random city. ${stats.unhappy} of ${stats.fans} fans want to move.`;
  } else {
    status.textContent = `Year ${stats.year}: ${moved} fans moved, ${stats.unhappy} still want to.`;
  }
  return stats;
}

function reset() {
  const s = settings();
  model?.delete();
  model = s.lattice
    ? new derby.Lattice(60, s.vacancy, s.legia, s.cellRadius, s.tolerance, s.seed)
    : new derby.City(s.fans, s.legia, s.radius, s.tolerance, s.square, s.warsaw, s.pull, s.seed);
  chart.clear();
  writeLink();
  report();
  draw();
  if (model.stats().unhappy === 0) pause();
}

function step() {
  const moved = model.step();
  const stats = report(moved);
  draw();
  if (stats.unhappy === 0) pause();
}

function tick() {
  step();
  if (playing) timer = setTimeout(tick, 1000 / settings().speed);
}

function play() {
  if (playing) return;
  if (model.stats().unhappy === 0) reset();
  playing = true;
  playButton.textContent = "Pause";
  tick();
}

function pause() {
  playing = false;
  clearTimeout(timer);
  playButton.textContent = "Play";
}

playButton.addEventListener("click", () => (playing ? pause() : play()));
$("step").addEventListener("click", () => {
  pause();
  step();
});
$("reset").addEventListener("click", () => {
  pause();
  form.elements.seed.value = Math.floor(Math.random() * 1e6);
  reset();
});
$("copy-link").addEventListener("click", async () => {
  try {
    await navigator.clipboard.writeText(location.href);
    $("status").textContent = "Link copied. It opens this city with the same seed.";
  } catch {
    $("status").textContent = `Copy this link: ${location.href}`;
  }
});

form.addEventListener("submit", (event) => event.preventDefault());
form.addEventListener("input", (event) => {
  showSettings();
  const name = event.target.name;
  if (name === "speed") return;
  if (name === "showUnhappy") {
    draw();
    return;
  }
  const wasPlaying = playing;
  pause();
  reset();
  if (wasPlaying) play();
});
window.addEventListener("resize", () => {
  draw();
  chart.draw();
});

readLink();
showSettings();
reset();
document.body.dataset.ready = "true";
