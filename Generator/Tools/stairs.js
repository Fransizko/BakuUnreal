// Küçə pilləkənləri (OSM highway=steps): yamaca uyğun əsl pillələr. Pillənin hündürlüyü 16 sm-ə qədərdir, eni yamacdan çıxır.
// draw(l,w,m): l ox xətti, w en, m material. Düz yerdə heç nə çəkilmir, orada adi səki qalır.
const RISE = .16, LIFT = .13, LONG = 3.5;
module.exports = ({ split, YR, inB, isSea, clsAt, onRoad, chunk, vert, quad }) => {
  const st = { ways: 0, treads: 0 };
  function tread(a, b, w, top, low, m) {
    const L = Math.hypot(b[0] - a[0], b[1] - a[1]); if (L < .05) return; const d = [(b[0] - a[0]) / L, (b[1] - a[1]) / L], n = [-d[1], d[0]], c = chunk(m, (a[0] + b[0]) / 2, (a[1] + b[1]) / 2), h = w / 2;
    const P = (s, t) => [a[0] + d[0] * s + n[0] * t, a[1] + d[1] * s + n[1] * t], A = P(-.01, -h), B = P(L + .01, -h), C = P(L + .01, h), D = P(-.01, h);
    const face = (p, q, N) => { const k = Math.hypot(q[0] - p[0], q[1] - p[1]), v = (r, y, u) => vert(c, [r[0], y, r[1]], N, [u / 2, y / 2]); quad(c, v(p, low, 0), v(q, low, k), v(q, top, k), v(p, top, 0)); };
    const v = p => vert(c, [p[0], top, p[1]], [0, 1, 0], [p[0] / 2, p[1] / 2]); quad(c, v(A), v(B), v(C), v(D));
    face(A, B, [-n[0], 0, -n[1]]); face(D, C, [n[0], 0, n[1]]); face(A, D, [-d[0], 0, -d[1]]); face(B, C, [d[0], 0, d[1]]); st.treads++;
  }
  const draw = (l, w, m) => {
    const p = split(l, .2), y = p.map((q, i) => { const r = p[Math.min(p.length - 1, i + 1)], o = p[Math.max(0, i - 1)], L = Math.hypot(r[0] - o[0], r[1] - o[1]) || 1, n = [-(r[1] - o[1]) / L, (r[0] - o[0]) / L], h = w * .45; return [YR(...q), YR(q[0] + n[0] * h, q[1] + n[1] * h), YR(q[0] - n[0] * h, q[1] - n[1] * h)]; });
    const hi = y.map(v => Math.max(...v)), lo = y.map(v => Math.min(...v)); if (Math.max(...hi) - Math.min(...hi) < .5) return; st.ways++;
    const free = i => inB(p[i][0], p[i][1], 2) && !isSea(...p[i]) && clsAt(...p[i]) !== 7 && !onRoad(...p[i]);
    let s = 0; while (s + 1 < p.length) {
      if (!free(s)) { s++; continue; } let e = s + 1, top = Math.max(hi[s], hi[e]), bot = Math.min(hi[s], hi[e]), len = Math.hypot(p[e][0] - p[s][0], p[e][1] - p[s][1]); const d0 = Math.atan2(p[e][1] - p[s][1], p[e][0] - p[s][0]);
      while (e + 1 < p.length && free(e + 1) && len < LONG) { const k = e + 1, t = Math.max(top, hi[k]), b = Math.min(bot, hi[k]), turn = Math.abs(Math.sin(Math.atan2(p[k][1] - p[e][1], p[k][0] - p[e][0]) - d0)); if (t - b > RISE || turn > .15) break; top = t; bot = b; len += Math.hypot(p[k][0] - p[e][0], p[k][1] - p[e][1]); e = k; }
      let low = 1e9; for (let i = s; i <= e; i++) low = Math.min(low, lo[i]); tread(p[s], p[e], w, top + LIFT, low - .25, m); s = e;
    }
  };
  return { draw, st };
};
