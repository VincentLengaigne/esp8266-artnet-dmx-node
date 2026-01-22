"use strict";

/* ========= DOM ========= */

const configForm = document.getElementById("configForm");
const unlockBtn  = document.getElementById("unlockBtn");
const submitBtn  = document.getElementById("submitBtn");

const machinename = document.getElementById("machinename");
const new_ssid = document.getElementById("new_ssid");
const new_password = document.getElementById("new_password");
const new_dmxadress = document.getElementById("new_dmxadress");

const otaBlock = document.getElementById("otaBlock");

const nomdelappareil = document.getElementById("nomdelappareil");
const ip = document.getElementById("ip");
const ssid = document.getElementById("ssid");
const wifiMode = document.getElementById("wifiMode");
const dmxStatus = document.getElementById("dmxStatus");
const dmxadress = document.getElementById("dmxadress");
const uptime = document.getElementById("uptime");
const firmware = document.getElementById("firmware");

const statusMsg = document.getElementById("statusMsg");

const changePinBtn = document.getElementById("changePinBtn");
const new_pin = document.getElementById("new_pin");
const factoryResetBtn = document.getElementById("factoryResetBtn");

const otaBtn = document.getElementById("otaBtn");
const otaFile = document.getElementById("otaFile");
const otaProgress = document.getElementById("otaProgress");

/* ========= STATUS ========= */

function refreshStatus() {
  fetch("/status")
    .then(r => r.json())
    .then(s => {
      nomdelappareil.textContent = s.device;
      ip.textContent = s.ip;
      ssid.textContent = s.ssid;
      dmxadress.textContent = s.artnet.dmxAddress;

      wifiMode.textContent = s.wifiMode;
      dmxStatus.textContent = s.artnet.active ? "🟢 Actif" : "🔴 Inactif";
      dmxStatus.style.color = s.artnet.active ? "green" : "red";

      uptime.textContent = formatUptime(s.uptime);
      firmware.textContent = s.firmware;

      if (s.locked) {
        configForm.classList.add("hidden");
        unlockBtn.style.display = "inline-block";
      } else {
        configForm.classList.remove("hidden");
        unlockBtn.style.display = "none";
      }

      if (otaBlock) {
        if (!s.locked && !s.artnet.active) {
          otaBlock.classList.remove("hidden");
        } else {
          otaBlock.classList.add("hidden");
        }
      }
    })
    .catch(() => {
      nomdelappareil.textContent = "Erreur";
    });
}

function formatUptime(sec) {
  const h = Math.floor(sec / 3600);
  const m = Math.floor((sec % 3600) / 60);
  const s = sec % 60;
  return `${h}h ${m}m ${s}s`;
}

setInterval(refreshStatus, 2000);
window.addEventListener("load", refreshStatus);

/* ========= CONFIG ========= */

function sendConfig() {
  const formData = new FormData();

  if (machinename.value) formData.append("newname", machinename.value);
  if (new_ssid.value) formData.append("newssid", new_ssid.value);
  if (new_password.value) formData.append("newpassword", new_password.value);
  if (new_dmxadress.value) formData.append("newdmxadress", new_dmxadress.value);

  fetch("/config", { method: "POST", body: formData })
    .then(r => r.text())
    .then(msg => {
      statusMsg.textContent = msg;
      statusMsg.style.color = msg.startsWith("Aucune") ? "orange" : "green";
      refreshStatus();
    })
    .catch(() => {
      statusMsg.textContent = "Erreur de communication";
      statusMsg.style.color = "red";
    });
}

submitBtn.addEventListener("click", sendConfig);

/* ========= UNLOCK ========= */

unlockBtn.addEventListener("click", () => {
  const pin = prompt("Code installateur :");
  if (!pin) return;

  fetch("/unlock", {
    method: "POST",
    body: new URLSearchParams({ pin })
  })
  .then(r => r.text())
  .then(msg => {
    alert(msg);
    refreshStatus();
  });
});

/* ========= CHANGE PIN ========= */

if (changePinBtn) {
  changePinBtn.addEventListener("click", () => {
    if (!new_pin.value || new_pin.value.length < 4) {
      alert("PIN invalide");
      return;
    }

    fetch("/changepin", {
      method: "POST",
      body: new URLSearchParams({ pin: new_pin.value })
    })
    .then(r => r.text())
    .then(alert);
  });
}

/* ========= FACTORY RESET ========= */
if (factoryResetBtn) {
  factoryResetBtn.addEventListener("click", async () => {

    if (!confirm("⚠️ Réinitialisation usine\n\nToutes les données seront perdues.")) {
      return;
    }

    const pin = prompt("PIN installateur :");
    if (!pin) return;

    try {
      const res = await fetch("/factoryreset", {
        method: "POST",
        body: new URLSearchParams({ pin })
      });

      const text = await res.text();

      if (!res.ok) {
        alert("❌ " + text);
        return;
      }

      alert("✅ " + text + "\n\nRedémarrage en cours…");

      // Optionnel : bloquer l’UI pendant le reboot
      document.body.innerHTML = "<h2>🔄 Redémarrage…</h2>";

    } catch (e) {
      alert("❌ Erreur de communication avec l’appareil");
    }
  });
}


/* ========= OTA ========= */

if (otaBtn) {
  otaBtn.onclick = () => {
    if (!otaFile.files.length) {
      alert("Sélectionnez un fichier .bin");
      return;
    }

    const data = new FormData();
    data.append("update", otaFile.files[0]);

    const xhr = new XMLHttpRequest();
    xhr.open("POST", "/ota", true);

    xhr.upload.onprogress = e => {
      if (e.lengthComputable && otaProgress) {
        otaProgress.value = (e.loaded / e.total) * 100;
      }
    };

    xhr.onload = () => alert(xhr.responseText);
    xhr.onerror = () => alert("Erreur OTA");

    xhr.send(data);
  };
}


