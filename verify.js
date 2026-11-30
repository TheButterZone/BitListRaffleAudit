
const participants = [
  "Alice",
  "Bob",
  "Charlie",
  "David",
  "Eve"
];

const blockHash =
  "00000000000000000001c06ea254f586aa8976278188c11fbc4231b19aa6a8de";

function mulberry32(seed) {
  return function () {
    let t = seed += 0x6D2B79F5;
    t = Math.imul(t ^ t >>> 15, t | 1);
    t ^= t + Math.imul(t ^ t >>> 7, t | 61);
    return ((t ^ t >>> 14) >>> 0) / 4294967296;
  };
}

function hashToSeed(hash) {
  return Number.parseInt(hash.slice(-8), 16);
}

function shuffle(participants, blockHash) {
  const rng = mulberry32(hashToSeed(blockHash));
  const shuffled = [...participants];

  for (let i = shuffled.length - 1; i > 0; i--) {
    const j = Math.floor(rng() * (i + 1));
    [shuffled[i], shuffled[j]] = [shuffled[j], shuffled[i]];
  }

  return shuffled;
}

console.log(shuffle(participants, blockHash));
