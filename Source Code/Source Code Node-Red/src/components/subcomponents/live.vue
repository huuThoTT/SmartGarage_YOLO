<template>
  <div class="container">
    <!-- Khung hiển thị khuôn mặt detect realtime -->
    <div class="face-detect">
      <h3>🧑‍💻 Khuôn mặt phát hiện (Realtime)</h3>
      <img :src="faceImageUrl" alt="Detected Face" />
    </div>
    <h1 class="title">🚗 Hệ Thống Quản Lý Bãi Đỗ Xe</h1>
    <div class="snapshots">
      <div class="entry-exit">
        <h3>📷 Ảnh Lúc Vào (UID: {{ currentUID }})</h3>
        <img :src="entryImage" alt="Ảnh vào" v-if="entryImage" />
        <p>Biển số: <strong>{{ entryPlate || 'Đang chờ...' }}</strong></p>
        <p>Thời gian: <strong>{{ entryTime || 'N/A' }}</strong></p>
      </div>
      <div class="entry-exit">
        <h3>📷 Ảnh Lúc Ra (UID: {{ currentUID }})</h3>
        <img :src="exitImage" alt="Ảnh ra" v-if="exitImage" />
        <p>Biển số: <strong>{{ exitPlate || 'Đang chờ...' }}</strong></p>
        <p>Thời gian: <strong>{{ exitTime || 'N/A' }}</strong></p>
      </div>
    </div>
    <div class="match-result" :class="{ matched: isMatched, unmatched: !isMatched && entryPlate && exitPlate }">
      <h2>{{ resultMessage }}</h2>
    </div>
    <div v-if="sentToESP32" style="margin-top:20px;">
      <div style="background:#e3f2fd;color:#1976d2;padding:18px 0;border-radius:8px;font-size:1.3em;">
        Đã gửi tín hiệu mở cổng cho ESP32!
      </div>
    </div>
  </div>
</template>

<script>
module.exports = {
  data() {
    return {
      currentUID: '',
      entryImage: '',
      entryPlate: '',
      entryTime: '',
      exitImage: '',
      exitPlate: '',
      exitTime: '',
      isMatched: false,
      resultMessage: 'Chưa có dữ liệu',
      faceImageUrl: '',
      sentToESP32: false,
      isExitAction: true,
      mqttClient: null
    };
  },
  mounted() {
    this.connectMQTT();
    this.fetchPlates();
    this.faceImageRefreshInterval = setInterval(this.fetchPlates, 2000);
    this.startFaceImageRefresh();
  },
  beforeDestroy() {
    if (this.faceImageRefreshInterval) {
      clearInterval(this.faceImageRefreshInterval);
    }
    if (this.mqttClient) {
      this.mqttClient.disconnect();
    }
  },
  methods: {
    connectMQTT() {
      // Check if Paho is available
      if (typeof Paho === 'undefined' || !Paho.MQTT) {
        console.error('Paho MQTT library not loaded. Please ensure the script is included.');
        this.resultMessage = 'Lỗi: Không tải được thư viện MQTT';
        return;
      }

      try {
        this.mqttClient = new Paho.MQTT.Client(
          "aeec373576624ac8acb0dd3fdd429fee.s1.eu.hivemq.cloud",
          Number(8884),
          "webclient-" + Math.random().toString(16).substr(2, 8)
        );
        this.mqttClient.onConnectionLost = (responseObject) => {
          console.error("MQTT connection lost:", responseObject.errorMessage);
          this.resultMessage = 'Lỗi: Mất kết nối MQTT';
        };
        this.mqttClient.onMessageArrived = (message) => {
          console.log("MQTT message arrived:", message.destinationName, message.payloadString);
        };
        const options = {
          useSSL: true,
          userName: "nblong22",
          password: "110904Book",
          onSuccess: () => {
            console.log("MQTT connected");
            this.resultMessage = 'Đã kết nối MQTT';
          },
          onFailure: (err) => {
            console.error("MQTT connect failed:", err.errorMessage);
            this.resultMessage = 'Lỗi: Không kết nối được MQTT';
          }
        };
        this.mqttClient.connect(options);
      } catch (e) {
        console.error('Error initializing MQTT client:', e);
        this.resultMessage = 'Lỗi: Không khởi tạo được MQTT';
      }
    },
    async fetchPlates() {
      try {
        const response = await fetch('http://localhost:5000/api/plates');
        const data = await response.json();
        if (Array.isArray(data) && data.length > 0) {
          let latestUID = '';
          let latestTime = '';
          data.forEach(item => {
            let t = item.entry_time || item.exit_time || '';
            if (t && (!latestTime || new Date(t) > new Date(latestTime))) {
              latestTime = t;
              if (item.key) {
                latestUID = item.key.split('_')[0];
              }
            }
          });
          if (latestUID) {
            this.currentUID = latestUID;
            const entryRecords = data.filter(item => item.key && item.key.startsWith(latestUID) && item.key.includes('entry'));
            const exitRecords = data.filter(item => item.key && item.key.startsWith(latestUID) && item.key.includes('exit'));
            const latestEntry = entryRecords.reduce((latest, item) => {
              if (!latest) return item;
              return new Date(item.entry_time) > new Date(latest.entry_time) ? item : latest;
            }, null);
            const latestExit = exitRecords.reduce((latest, item) => {
              if (!latest) return item;
              return new Date(item.exit_time) > new Date(latest.exit_time) ? item : latest;
            }, null);
            this.setEntryExit(latestEntry, latestExit);
            this.checkMatch();
          } else {
            this.clearEntryExit();
            this.resultMessage = 'Chưa có dữ liệu';
            this.isMatched = false;
          }
        } else {
          this.clearEntryExit();
          this.resultMessage = 'Chưa có dữ liệu';
          this.isMatched = false;
        }
      } catch (e) {
        console.error('Không fetch được dữ liệu từ API Python:', e);
        this.clearEntryExit();
        this.resultMessage = 'Lỗi kết nối API';
        this.isMatched = false;
      }
    },
    setEntryExit(latestEntry, latestExit) {
      if (latestEntry) {
        this.entryPlate = latestEntry.license_plate || '';
        this.entryTime = latestEntry.entry_time || '';
        this.entryImage = latestEntry.entry_image
          ? (latestEntry.entry_image.startsWith('data:image')
              ? latestEntry.entry_image
              : `data:image/jpeg;base64,${latestEntry.entry_image}`)
          : '';
      } else {
        this.entryPlate = '';
        this.entryTime = '';
        this.entryImage = '';
      }
      if (latestExit) {
        this.exitPlate = latestExit.license_plate || '';
        this.exitTime = latestExit.exit_time || '';
        this.exitImage = latestExit.exit_image
          ? (latestExit.exit_image.startsWith('data:image')
              ? latestExit.exit_image
              : `data:image/jpeg;base64,${latestExit.exit_image}`)
          : '';
      } else {
        this.exitPlate = '';
        this.exitTime = '';
        this.exitImage = '';
      }
    },
    clearEntryExit() {
      this.entryPlate = '';
      this.entryTime = '';
      this.entryImage = '';
      this.exitPlate = '';
      this.exitTime = '';
      this.exitImage = '';
    },
    checkMatch() {
      if (this.entryPlate && this.exitPlate) {
        this.isMatched = this.entryPlate === this.exitPlate;
        this.resultMessage = this.isMatched
          ? 'Biển số khớp! Xác nhận thành công.'
          : 'Biển số không khớp! Báo động!';
        if (this.isMatched && this.currentUID && this.isExitAction) {
          this.sendPlateMatchAllow(this.currentUID);
        }
      } else {
        this.resultMessage = 'Chưa đủ dữ liệu để so sánh';
      }
    },
    sendPlateMatchAllow(uid) {
      if (this.mqttClient && this.mqttClient.isConnected()) {
        const msg = new Paho.MQTT.Message(uid);
        msg.destinationName = "/MQTT/PlateMatchAllow";
        this.mqttClient.send(msg);
        this.sentToESP32 = true;
        console.log("Sent PlateMatchAllow for UID:", uid);
        setTimeout(() => { this.sentToESP32 = false; }, 3000);
      }
    },
    startFaceImageRefresh() {
      setInterval(() => {
        this.faceImageUrl = 'http://localhost:8080/output.jpg?t=' + Date.now();
      }, 500);
    },
  }
}
</script>

<style scoped>
.container {
  padding: 40px;
  text-align: center;
  max-width: 1400px;
  margin: 0 auto;
}
.title {
  font-size: 3em;
  margin-bottom: 30px;
}
.face-detect {
  margin-bottom: 40px;
}
.face-detect img {
  width: 30vw;
  max-width: 400px;
  border: 3px solid #007bff;
  border-radius: 10px;
}
.face-detect h3 {
  font-size: 1.8em;
  margin-bottom: 15px;
}
.snapshots {
  display: flex;
  justify-content: space-around;
  gap: 40px;
  margin-bottom: 40px;
}
.entry-exit {
  width: 48%;
}
.entry-exit img {
  width: 100%;
  max-width: 40vw;
  border: 3px solid #333;
  border-radius: 10px;
}
.entry-exit h3 {
  font-size: 1.8em;
  margin-bottom: 15px;
}
.entry-exit p {
  font-size: 1.4em;
  margin: 10px 0;
}
.match-result {
  padding: 30px;
  border-radius: 10px;
}
.match-result h2 {
  font-size: 2.2em;
}
.matched {
  background-color: #d4edda;
  color: #155724;
}
.unmatched {
  background-color: #f8d7da;
  color: #721c24;
}
@media (max-width: 768px) {
  .container {
    padding: 20px;
  }
  .title {
    font-size: 2.2em;
  }
  .face-detect img {
    width: 80vw;
    max-width: 300px;
  }
  .face-detect h3 {
    font-size: 1.4em;
  }
  .snapshots {
    flex-direction: column;
    gap: 20px;
  }
  .entry-exit {
    width: 100%;
  }
  .entry-exit img {
    max-width: 80vw;
  }
  .entry-exit h3 {
    font-size: 1.4em;
  }
  .entry-exit p {
    font-size: 1.2em;
  }
  .match-result h2 {
    font-size: 1.6em;
  }
}
</style>