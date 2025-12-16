const express = require("express");
const axios = require("axios");

const app = express();
const PORT = 3000;

// ===============================
// KONFIGURASI ANTARES (UNNES)
// ===============================
const ANTARES_URL_LATEST =
  "http://platform-iot.unnes.ac.id/~/antares-cse/antares-id/projekakhir2/projek/la";

const ANTARES_URL_POST =
  "http://platform-iot.unnes.ac.id/~/antares-cse/antares-id/projekakhir2/projek";

const ANTARES_API_KEY =
  "627f690d5518221d:ac109ca07d0410d8";

// ===============================
// MIDDLEWARE
// ===============================
app.use(express.static("public"));
app.use(express.json());

// ===============================
// API AMBIL DATA SUHU (UPLINK)
// ===============================
app.get("/api/suhu", async (req, res) => {
  try {
    const response = await axios.get(ANTARES_URL_LATEST, {
      headers: {
        "X-M2M-Origin": ANTARES_API_KEY,
        "Accept": "application/json"
      }
    });

    const content = response.data["m2m:cin"].con;
    const data = typeof content === "string"
      ? JSON.parse(content)
      : content;

    res.json({
      suhu: data.data.Temp,
      status: data.data.FoodStatus
    });

  } catch (error) {
    console.error("ERROR AMBIL SUHU:", error.response?.data || error.message);
    res.status(500).json({ error: "Gagal ambil data suhu" });
  }
});

// ===============================
// API KIRIM BATAS SUHU (DOWNLINK)
// ===============================
app.post("/api/batas-suhu", async (req, res) => {
  try {
    const batas = req.body.batas;

    const payload = {
      "m2m:cin": {
        "con": JSON.stringify({
          type: "downlink",
          batas: batas
        }),
        "cnf": "application/json"
      }
    };
    

    await axios.post(
      ANTARES_URL_POST,
      payload,
      {
        headers: {
          "X-M2M-Origin": ANTARES_API_KEY,
          "Content-Type": "application/json;ty=4",
          "Accept": "application/json"
        }
      }
    );

    res.json({
      message: "Batas suhu berhasil dikirim",
      batas: batas
    });

  } catch (error) {
    console.error("ERROR DOWNLINK:", error.response?.data || error.message);
    res.status(500).json({ error: "Gagal kirim batas suhu" });
  }
});

// ===============================
// JALANKAN SERVER
// ===============================
app.listen(PORT, () => {
  console.log(`Web lokal jalan di http://localhost:${PORT}`);
});
