/*********************************************************************
 * @file  PageWeb.h
 * @author L. Sergeev, J. Osmane
 * @brief Page de pilotage servie par l'ESP (HTML + CSS + JS, en flash)
 *********************************************************************/
#ifndef PAGE_WEB_H_
#define PAGE_WEB_H_

#include <Arduino.h>

// la page est stockée en flash
static const char PAGE_WEB[] PROGMEM = R"PAGE(<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
<title>Voiture RC</title>
<style>
  body { font-family: sans-serif; margin: 0; padding: 16px; background: #1d2327; color: #eee;
         user-select: none; touch-action: none; }
  h1 { font-size: 20px; margin: 0 0 8px; }
  #lien { display: inline-block; width: 12px; height: 12px; border-radius: 50%; background: #c33; }
  #lien.ok { background: #3c3; }
  /* joystick : socle octogonal comme un stick de manette */
  #joy { position: relative; width: 260px; height: 260px; margin: 24px auto 8px; }
  #socle { position: absolute; inset: 0; background: #2f3a40;
           clip-path: polygon(100% 50%, 85.4% 14.6%, 50% 0, 14.6% 14.6%, 0 50%, 14.6% 85.4%, 50% 100%, 85.4% 85.4%); }
  #croix { position: absolute; inset: 0; background:
           linear-gradient(#3d4a51, #3d4a51) center / 2px 100% no-repeat,
           linear-gradient(#3d4a51, #3d4a51) center / 100% 2px no-repeat; }
  #stick { position: absolute; left: 50%; top: 50%; width: 76px; height: 76px; margin: -38px 0 0 -38px;
           border-radius: 50%; background: #9aa5ab; box-shadow: 0 3px 8px #0008; }
  #valeurs { text-align: center; font-family: monospace; font-size: 15px; }
  #etat { margin-top: 16px; font-family: monospace; font-size: 15px; white-space: pre; }
</style>
</head>
<body>
<h1><span id="lien"></span> Voiture RC</h1>
<div id="joy"><div id="socle"></div><div id="croix"></div><div id="stick"></div></div>
<div id="valeurs">vitesse 0 %  direction 0 %</div>
<div id="etat">en attente de la voiture...</div>
<script>
const PERIODE_COMMANDE_MS = 100;  // = config::reseau::PERIODE_COMMANDE_MS
const COURSE = 92;     // px : déplacement max du stick (sommets de l'octogone)
const ZONE_MORTE = 6;  // % : en dessous on considère 0
const joy = document.getElementById('joy');
const stick = document.getElementById('stick');
const valeurs = document.getElementById('valeurs');
const lien = document.getElementById('lien');
const etat = document.getElementById('etat');
let ws = null;
let vitesse = 0, direction = 0;
let doigt = null;  // pointeur qui tient le stick

function connecter() {
  ws = new WebSocket('ws://' + location.hostname + ':81/');
  ws.onopen = () => lien.classList.add('ok');
  ws.onclose = () => { lien.classList.remove('ok'); setTimeout(connecter, 1000); };
  ws.onmessage = (m) => {
    const e = JSON.parse(m.data);
    if (e.t === 'err') { etat.textContent = 'erreur : ' + e.msg; return; }
    etat.textContent = 'mode     ' + e.mode + '\nvitesse  ' + e.v + ' %  (consigne ' + e.c + ')'
                     + '\ndirection ' + e.dir + ' %\ndistance ' + (e.dist < 0 ? '?' : e.dist + ' cm');
  };
}

// rayon max de l'octogone dans la direction a (sommets tous les 45°, à 0°, 45°, 90°...)
function rayonOctogone(a) {
  const huitieme = Math.PI / 4;
  const phi = ((a % huitieme) + huitieme) % huitieme - huitieme / 2;
  return COURSE * Math.cos(huitieme / 2) / Math.cos(phi);
}

function pourcent(px) {
  const p = Math.round(px / COURSE * 100);
  return Math.abs(p) < ZONE_MORTE ? 0 : Math.max(-100, Math.min(100, p));
}

// place le stick et calcule vitesse (haut = avant) et direction (droite = positif)
function bouger(e) {
  const r = joy.getBoundingClientRect();
  let dx = e.clientX - (r.left + r.width / 2);
  let dy = e.clientY - (r.top + r.height / 2);
  const d = Math.hypot(dx, dy);
  const max = rayonOctogone(Math.atan2(dy, dx));
  if (d > max) { dx *= max / d; dy *= max / d; }
  stick.style.transform = 'translate(' + dx + 'px,' + dy + 'px)';
  direction = pourcent(dx);
  vitesse = pourcent(-dy);
  valeurs.textContent = 'vitesse ' + vitesse + ' %  direction ' + direction + ' %';
}

// on lâche : retour au centre
function lacher(e) {
  if (e.pointerId !== doigt) return;
  doigt = null;
  vitesse = 0; direction = 0;
  stick.style.transform = '';
  valeurs.textContent = 'vitesse 0 %  direction 0 %';
}

joy.addEventListener('pointerdown', (e) => {
  if (doigt !== null) return;
  doigt = e.pointerId;
  joy.setPointerCapture(e.pointerId);
  bouger(e);
});
joy.addEventListener('pointermove', (e) => { if (e.pointerId === doigt) bouger(e); });
joy.addEventListener('pointerup', lacher);
joy.addEventListener('pointercancel', lacher);

// Envoi en continu : sert aussi de battement de coeur pour le chien de garde
setInterval(() => {
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send('C ' + vitesse + ' ' + direction);
  }
}, PERIODE_COMMANDE_MS);

// Téléphone verrouillé ou onglet caché : on arrête tout
document.addEventListener('visibilitychange', () => {
  if (document.hidden && ws && ws.readyState === WebSocket.OPEN) {
    ws.send('C 0 0');
    ws.close();
  }
});

connecter();
</script>
</body>
</html>
)PAGE";

#endif
