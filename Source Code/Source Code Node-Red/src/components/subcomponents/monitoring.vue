<template>
  <b-row style="margin-top:5%;margin-left:5%;margin-right:5%;">
    <b-row>
      <b-col cols="4">
        <canvas ref="temp" height="210"></canvas>
      </b-col>
      <b-col cols="4">
        <canvas ref="hum" height="210"></canvas>
      </b-col>
      <b-col cols="4">
        <canvas ref="pres" height="210"></canvas>
      </b-col>
    </b-row>
    <b-col cols="12">
      <b-button v-if="role === 'ADMIN'" variant="primary" @click="rotateServo('servo1')" class="mb-3">
        Rotate Servo 1 to 90°
      </b-button>
      <b-button v-if="role === 'ADMIN'" variant="primary" @click="rotateServo('servo2')" class="mb-3">
        Rotate Servo 2 to 90°
      </b-button>
      <b-pagination v-model="currentPage" :total-rows="rows" :per-page="perPage" aria-controls="my-table"
        style="float:right;"></b-pagination>
      <p class="mt-3">Current Page: {{ currentPage }}</p>
      <b-table id="my-table" :items="items" :per-page="perPage" :current-page="currentPage" small>
      </b-table>
    </b-col>
    <div id="fireAlertToast" class="toast">
      <div class="toast-content">
        <div class="icon">!</div>
        <div class="message">
          <span class="warning">Warning</span>
          <span id="toastMessage">This is an alert message!</span>
        </div>
      </div>
      <button id="closeToast" class="close-btn">×</button>
    </div>
  </b-row>
</template>

<script>
module.exports = {
  data() {
    return {
      role: localStorage.getItem("role"),
      perPage: 5,
      currentPage: 1,
      items: [],
      client: null,
      isMonitoring: false,
      isConnecting: false,
      temp: [],
      tempLabels: [],
      tmpChart: null,
      humidity: [],
      humLabels: [],
      humChart: null,
      pressure: [],
      presLabels: [],
      presChart: null,
    };
  },
  mounted() {
    this.retrieveData();
    this.monitor();
    this.createChart();
  },
  computed: {
    rows() {
      return this.items.length;
    },
  },
  methods: {
    rotateServo(msg) {
      if (!this.client || !this.client.isConnected()) {
        console.warn("MQTT client is not connected, attempting to reconnect...");
        this.connect();
        setTimeout(() => {
          if (this.client && this.client.isConnected()) {
            this.sendServoMessage(msg);
          } else {
            console.error("Failed to connect to MQTT broker");
          }
        }, 2000);
      } else {
        this.sendServoMessage(msg);
      }
    },
    sendServoMessage(msg) {
      let servoMsg = msg;
      if (!localStorage.getItem(msg)) {
        localStorage.setItem(msg, "open_" + msg);
        servoMsg = "open_" + msg;
      } else if (localStorage.getItem(msg).startsWith("open")) {
        localStorage.setItem(msg, "close_" + msg);
        servoMsg = "close_" + msg;
      } else if (localStorage.getItem(msg).startsWith("close")) {
        localStorage.setItem(msg, "open_" + msg);
        servoMsg = "open_" + msg;
      }
      const message = new Paho.MQTT.Message(servoMsg);
      message.destinationName = "/MQTT/Servo";
      this.client.send(message);
      console.log(`Sent message ${servoMsg} to servo via MQTT`);
    },
    createChart() {
      var context = this.$refs["temp"].getContext("2d");
      this.tmpChart = new Chart(context, {
        type: "line",
        data: {
          labels: this.tempLabels,
          datasets: [
            {
              label: "Temperature (°C)",
              fill: true,
              backgroundColor: "rgba(255,99,132,0.2)",
              borderColor: "rgba(255,99,132,1)",
              borderWidth: 1,
              lineTension: 0.0,
              pointRadius: 1,
              data: this.temp,
            },
          ],
        },
        options: {
          plugins: {
            title: {
              display: true,
              text: "Temperatures",
            },
          },
        },
      });

      var context2 = this.$refs["hum"].getContext("2d");
      this.humChart = new Chart(context2, {
        type: "line",
        data: {
          labels: this.humLabels,
          datasets: [
            {
              label: "Humidity (%)",
              fill: true,
              backgroundColor: "rgba(179,181,198,0.2)",
              borderColor: "rgba(179,181,198,1)",
              borderWidth: 1,
              lineTension: 0.0,
              pointRadius: 1,
              data: this.humidity,
            },
          ],
        },
        options: {
          plugins: {
            title: {
              display: true,
              text: "Humidity",
            },
          },
        },
      });

      var context3 = this.$refs["pres"].getContext("2d");
      this.presChart = new Chart(context3, {
        type: "line",
        data: {
          labels: this.presLabels,
          datasets: [
            {
              label: "Pressure (ATM)",
              fill: true,
              backgroundColor: "rgba(90,181,198,0.2)",
              borderColor: "rgba(90,181,198,1)",
              borderWidth: 1,
              lineTension: 0.0,
              pointRadius: 1,
              data: this.pressure,
            },
          ],
        },
        options: {
          plugins: {
            title: {
              display: true,
              text: "Pressure",
            },
          },
        },
      });
    },
    retrieveData() {
      axios
        .get("http://127.0.0.1:1880/tuts/IoTParameters")
        .then((resp) => {
          this.items = resp.data;
          console.log("IoT Parameters response:", resp.data);
        })
        .catch((errors) => {
          console.error("Error fetching IoT parameters:", errors.message);
        });
    },
    monitor() {
      this.isMonitoring = !this.isMonitoring;
      if (this.isMonitoring) {
        this.connect();
      } else if (this.client && this.client.isConnected()) {
        this.client.disconnect();
        console.log("MQTT client disconnected");
      }
    },
    connect() {
      if (this.isConnecting || (this.client && this.client.isConnected())) {
        console.log("MQTT client is already connecting or connected");
        return;
      }
      if (!window.Paho) {
        console.error("Paho MQTT script not loaded, retrying...");
        setTimeout(() => this.connect(), 1000);
        return;
      }
      this.isConnecting = true;
      let self = this;
      let clientid = "iot-code-mechanic" + Math.floor(Math.random() * 8999 + 1000);
      self.client = new Paho.MQTT.Client(
        "aeec373576624ac8acb0dd3fdd429fee.s1.eu.hivemq.cloud",
        8883,
        clientid
      );

      self.client.onConnectionLost = (responseObject) => {
        console.log("Connection lost:", responseObject.errorMessage);
        self.isConnecting = false;
        setTimeout(() => this.connect(), 5000);
      };

      self.client.onMessageArrived = (message) => {
        var d = new Date();
        var n = d.toLocaleTimeString();

        if (message.destinationName === "/MQTT/FireAlert") {
          const alertMessage = message.payloadString;
          console.warn("Fire alert:", alertMessage);
          self.showFireAlert("WARNING: " + alertMessage);
        }

        if (message.destinationName === "/MQTT/Temp") {
          self.items[0].sensor_reading = Number(message.payloadString).toFixed(2) + " °C";
          let tmp = Number(message.payloadString).toFixed(2);
          if (self.tempLabels.length < 10) {
            self.temp.push(tmp);
            self.tempLabels.push(n);
          } else {
            self.temp.shift();
            self.tempLabels.shift();
            self.temp.push(tmp);
            self.tempLabels.push(n);
          }
          if (self.tmpChart) self.tmpChart.update("none");
        }

        if (message.destinationName === "/MQTT/Humidity") {
          self.items[1].sensor_reading = Number(message.payloadString).toFixed(2) + " %";
          let tmp = Number(message.payloadString).toFixed(2);
          if (self.humLabels.length < 10) {
            self.humidity.push(tmp);
            self.humLabels.push(n);
          } else {
            self.humidity.shift();
            self.humLabels.shift();
            self.humidity.push(tmp);
            self.humLabels.push(n);
          }
          if (self.humChart) self.humChart.update("none");
        }

        if (message.destinationName === "/MQTT/Pressure") {
          self.items[2].sensor_reading = message.payloadString + " ATM";
          let tmp = Number(message.payloadString).toFixed(2);
          if (self.presLabels.length < 10) {
            self.pressure.push(tmp);
            self.presLabels.push(n);
          } else {
            self.pressure.shift();
            self.presLabels.shift();
            self.pressure.push(tmp);
            self.presLabels.push(n);
          }
          if (self.presChart) self.presChart.update("none");
        }

        if (message.destinationName === "/MQTT/Servo") {
          console.log("Servo status:", message.payloadString);
        }

        if (message.destinationName === "/MQTT/Slot") {
          console.log("Slot status:", message.payloadString);
        }
      };

      self.client.connect({
        onSuccess: () => {
          console.log("Connected to MQTT broker");
          self.isConnecting = false;
          self.client.subscribe("/MQTT/Servo");
          self.client.subscribe("/MQTT/Temp");
          self.client.subscribe("/MQTT/Humidity");
          self.client.subscribe("/MQTT/Pressure");
          self.client.subscribe("/MQTT/FireAlert");
          self.client.subscribe("/MQTT/Slot");
        },
        onFailure: (err) => {
          console.error("Failed to connect to MQTT broker:", err.errorMessage);
          self.isConnecting = false;
          setTimeout(() => this.connect(), 5000);
        },
        userName: "nblong22",
        password: "110904Book",
        keepAliveInterval: 15,
        useSSL: true,
        timeout: 15000,
      });
    },
    showFireAlert(message) {
      var toast = document.getElementById("fireAlertToast");
      var toastMessage = document.getElementById("toastMessage");
      var closeButton = document.getElementById("closeToast");

      toastMessage.innerHTML = message;
      toast.className = "toast show";

      setTimeout(() => {
        toast.className = toast.className.replace("show", "");
      }, 3000);

      closeButton.onclick = () => {
        toast.className = toast.className.replace("show", "");
      };
    },
    beforeDestroy() {
      if (this.client && this.client.isConnected()) {
        this.client.disconnect();
        console.log("MQTT client disconnected");
      }
    },
  },
};
</script>

<style>
.toast {
  visibility: hidden;
  min-width: 600px;
  min-height: 150px;
  background-color: #fff;
  box-shadow: 0 5px 20px rgba(0, 0, 0, 0.15);
  border-left: 6px solid #ff4444;
  border-radius: 8px;
  padding: 20px;
  position: fixed;
  z-index: 1000;
  left: 50%;
  top: 50%;
  transform: translate(-50%, -50%);
  opacity: 0;
  transition: all 0.5s cubic-bezier(0.68, -0.55, 0.265, 1.35);
}

.toast.show {
  visibility: visible;
  opacity: 1;
  animation: bounceIn 0.6s cubic-bezier(0.68, -0.55, 0.265, 1.35);
}

.toast-content {
  display: flex;
  align-items: center;
  gap: 20px;
}

.icon {
  width: 40px;
  height: 40px;
  background: #ff4444;
  border-radius: 50%;
  display: flex;
  align-items: center;
  justify-content: center;
  font-size: 24px;
  font-weight: bold;
  color: white;
}

.message {
  display: flex;
  flex-direction: column;
  gap: 5px;
}

.warning {
  font-size: 20px;
  font-weight: bold;
  color: #ff4444;
  text-transform: uppercase;
  letter-spacing: 1px;
}

#toastMessage {
  font-size: 16px;
  color: #666;
}

.close-btn {
  position: absolute;
  top: 10px;
  right: 10px;
  background: none;
  border: none;
  color: #999;
  font-size: 24px;
  cursor: pointer;
  transition: color 0.3s ease;
  padding: 5px 10px;
}

.close-btn:hover {
  color: #ff4444;
}

@keyframes bounceIn {
  0% {
    transform: translate(-50%, -50%) scale(0.3);
    opacity: 0;
  }
  50% {
    transform: translate(-50%, -50%) scale(1.05);
    opacity: 0.8;
  }
  70% {
    transform: translate(-50%, -50%) scale(0.9);
    opacity: 0.9;
  }
  100% {
    transform: translate(-50%, -50%) scale(1);
    opacity: 1;
  }
}

@keyframes pulse {
  0% {
    transform: scale(1);
  }
  50% {
    transform: scale(1.1);
  }
  100% {
    transform: scale(1);
  }
}

.icon {
  animation: pulse 2s infinite;
}
</style>