const configForm = document.getElementById("configForm");
const unlockBtn  = document.getElementById("unlockBtn");

const nomdelappareil = document.getElementById("nomdelappareil");
const ip = document.getElementById("ip");
const ssid = document.getElementById("ssid");
const dmxadress = document.getElementById("dmxadress");

const wifiMode = document.getElementById("wifiMode");
const dmxStatus = document.getElementById("dmxStatus");
const uptime = document.getElementById("uptime");
const firmware = document.getElementById("firmware");

const statusMsg = document.getElementById("statusMsg");

// ---------------- STATUS ----------------

function refreshStatus() {
  fetch("/status")
    .then(r => r.json())
    .then(s => {

      // Infos système
      nomdelappareil.innerText = s.device;
      ip.innerText = s.ip;
      ssid.innerText = s.ssid;
      dmxadress.innerText = s.artnet.dmxAddress;

      wifiMode.innerText = s.wifiMode;
      dmxStatus.innerText = s.artnet.active ? "🟢 Actif" : "🔴 Inactif";
      dmxStatus.style.color = s.artnet.active ? "green" : "red";

      uptime.innerText = formatUptime(s.uptime);
      firmware.innerText = s.firmware;

      // 🔒 MODE INSTALLATEUR (POINT UNIQUE)
      if (s.locked) {
        configForm.classList.add("hidden");
        unlockBtn.style.display = "inline-block";
      } else {
        configForm.classList.remove("hidden");
        unlockBtn.style.display = "none";
      }
      if (!s.locked && !s.artnet.active) {
  otaBlock.classList.remove("hidden");
} else {
  otaBlock.classList.add("hidden");
}
    })
    .catch(() => {
      nomdelappareil.innerText = "Erreur";
    });
}

function formatUptime(sec) {
  const h = Math.floor(sec / 3600);
  const m = Math.floor((sec % 3600) / 60);
  const s = sec % 60;
  return `${h}h ${m}m ${s}s`;
}

setInterval(refreshStatus, 2000);
window.onload = refreshStatus;

// ---------------- CONFIG ----------------

function sendConfig() {
  const formData = new FormData();

  const name = machinename.value;
  const ssidVal = new_ssid.value;
  const pass = new_password.value;
  const dmx  = new_dmxadress.value;

  if (name) formData.append("newname", name);
  if (ssidVal) formData.append("newssid", ssidVal);
  if (pass) formData.append("newpassword", pass);
  if (dmx)  formData.append("newdmxadress", dmx);

  fetch("/config", { method: "POST", body: formData })
    .then(r => r.text())
    .then(msg => {
      statusMsg.innerText = msg;
      statusMsg.style.color = msg.includes("Aucune") ? "orange" : "green";

      if (!msg.includes("Aucune")) {
        machinename.value = "";
        new_ssid.value = "";
        new_password.value = "";
        new_dmxadress.value = "";
      }

      refreshStatus();
    })
    .catch(() => {
      statusMsg.innerText = "Erreur de communication";
      statusMsg.style.color = "red";
    });
}

submitBtn.addEventListener("click", e => {
  e.preventDefault();
  sendConfig();
});

// ---------------- UNLOCK ----------------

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
    refreshStatus(); // 🔥 ESSENTIEL
  });
});

// ---------------- CHANGE PIN ----------------

changePinBtn.addEventListener("click", e => {
  e.preventDefault();

  const pin = new_pin.value;
  if (!pin || pin.length < 4) {
    alert("PIN invalide (min 4 chiffres)");
    return;
  }

  fetch("/changepin", {
    method: "POST",
    body: new URLSearchParams({ pin })
  })
  .then(r => r.text())
  .then(msg => {
    alert(msg);
    new_pin.value = "";
  });
});

// ---------------- FACTORY RESET ----------------

factoryResetBtn.addEventListener("click", e => {
  e.preventDefault();

  if (!confirm("⚠️ Réinitialisation usine.\nToutes les données seront perdues.\nContinuer ?")) {
    return;
  }

  const pin = prompt("Confirmez le PIN installateur :");
  if (!pin) return;

  fetch("/factoryreset", {
    method: "POST",
    body: new URLSearchParams({ pin })
  })
  .then(r => r.text())
  .then(msg => alert(msg))
  .catch(() => alert("Erreur de communication"));
});

const otaBtn = document.getElementById("otaBtn");
const otaFile = document.getElementById("otaFile");
const otaProgress = document.getElementById("otaProgress");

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
    if (e.lengthComputable) {
      otaProgress.value = (e.loaded / e.total) * 100;
    }
  };

  xhr.onload = () => {
    alert(xhr.responseText);
  };

  xhr.onerror = () => {
    alert("Erreur OTA");
  };

  xhr.send(data);
};
