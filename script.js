// Chaos Effects - pagina oficial

// --- Probador de caos: efecto aleatorio ---
const simBtn = document.getElementById("sim-btn");
const simResult = document.getElementById("sim-result");
const effectNames = [...document.querySelectorAll(".effect-card")]
  .map(card => card.textContent.replace(/^\d+/, "").trim());

simBtn.addEventListener("click", () => {
  let ticks = 0;
  simBtn.disabled = true;
  const spin = setInterval(() => {
    simResult.textContent = effectNames[Math.floor(Math.random() * effectNames.length)];
    ticks++;
    if (ticks > 12) {
      clearInterval(spin);
      simBtn.disabled = false;
      simResult.classList.remove("pop");
      void simResult.offsetWidth; // reinicia la animacion
      simResult.classList.add("pop");
    }
  }, 70);
});

// --- Buscador de efectos ---
const search = document.getElementById("search");
const cards = [...document.querySelectorAll(".effect-card")];
const count = document.getElementById("search-count");

function normalize(text) {
  return text.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "");
}
function updateCount(visible) {
  count.textContent = visible === cards.length
    ? "Mostrando los " + cards.length + " efectos"
    : "Mostrando " + visible + " de " + cards.length + " efectos";
}
updateCount(cards.length);

search.addEventListener("input", () => {
  const query = normalize(search.value.trim());
  let visible = 0;
  for (const card of cards) {
    const match = normalize(card.textContent).includes(query);
    card.classList.toggle("hidden", !match);
    if (match) visible++;
  }
  updateCount(visible);
});
