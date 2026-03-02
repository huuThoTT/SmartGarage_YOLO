#include <WebServer.h>
#include <WiFi.h>
#include <esp32cam.h>
#include <PubSubClient.h>
#include <tensorflow/lite/micro/all_ops_resolver.h>
#include <tensorflow/lite/micro/micro_error_reporter.h>
#include <tensorflow/lite/micro/micro_interpreter.h>
#include <tensorflow/lite/schema/schema_generated.h>
#include "model_data.h" // Generated from scrfd_2.5g_bnkps.tflite

// Wi-Fi credentials
const char* WIFI_SSID = "BaoLong";
const char* WIFI_PASS = "110904Book";

// MQTT credentials
const char* mqtt_server = "aeec373576624ac8acb0dd3fdd429fee.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_username = "nblong22";
const char* mqtt_password = "110904Book";
const char* faceTopic = "/MQTT/FaceDetection";

WiFiClientSecure espClient;
PubSubClient client(espClient);
WebServer server(80);

static auto loRes = esp32cam::Resolution::find(320, 240);
static auto midRes = esp32cam::Resolution::find(350, 530);
static auto hiRes = esp32cam::Resolution::find(800, 600);

// TFLite Micro setup
tflite::MicroErrorReporter micro_error_reporter;
tflite::AllOpsResolver resolver;
const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;
uint8_t* tensor_arena = nullptr;
const int kTensorArenaSize = 300 * 1024; // Adjust based on model size

// SCRFD parameters
const int input_size[] = {320, 320}; // Adjusted for ESP32-CAM (originally 640x640)
const float nms_thresh = 0.4;
const float det_thresh = 0.5;
const int fmc = 3;
const int feat_stride_fpn[] = {8, 16, 32};
const int num_anchors = 2;
bool use_kps = true;

// Function prototypes
void softmax(float* z, int rows, int cols, float* output);
void distance2bbox(float* points, float* distance, int num_points, float* bboxes, int max_width, int max_height);
void distance2kps(float* points, float* distance, int num_points, float* kpss, int max_width, int max_height);
void nms(float* dets, int num_dets, float thresh, int* keep, int& keep_count);

// MQTT reconnect
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientID = "ESP32CAMClient-" + String(random(0xffff), HEX);
    if (client.connect(clientID.c_str(), mqtt_username, mqtt_password)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// Serve JPEG
void serveJpg() {
  auto frame = esp32cam::capture();
  if (frame == nullptr) {
    Serial.println("CAPTURE FAIL");
    server.send(503, "", "");
    return;
  }
  Serial.printf("CAPTURE OK %dx%d %db\n", frame->getWidth(), frame->getHeight(), frame->size());

  // Face detection
  bool face_detected = runFaceDetection(frame);
  String face_status = face_detected ? "face_detected" : "no_face";
  client.publish(faceTopic, face_status.c_str(), 1);
  Serial.println("Published face detection status: " + face_status);

  server.setContentLength(frame->size());
  server.send(200, "image/jpeg");
  WiFiClient client = server.client();
  frame->writeTo(client);
}

// Handle JPEG endpoints
void handleJpgLo() {
  if (!esp32cam::Camera.changeResolution(loRes)) {
    Serial.println("SET-LO-RES FAIL");
  }
  serveJpg();
}

void handleJpgHi() {
  if (!esp32cam::Camera.changeResolution(hiRes)) {
    Serial.println("SET-HI-RES FAIL");
  }
  serveJpg();
}

void handleJpgMid() {
  if (!esp32cam::Camera.changeResolution(midRes)) {
    Serial.println("SET-MID-RES FAIL");
  }
  serveJpg();
}

// MJPEG stream
void handleStream() {
  WiFiClient client = server.client();
  String response = "HTTP/1.1 200 OK\r\n";
  response += "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
  client.print(response);

  while (client.connected()) {
    auto frame = esp32cam::capture();
    if (frame == nullptr) {
      Serial.println("CAPTURE FAIL STREAM");
      break;
    }
    // Face detection
    bool face_detected = runFaceDetection(frame);
    String face_status = face_detected ? "face_detected" : "no_face";
    client.publish(faceTopic, face_status.c_str(), 1);
    Serial.println("Published face detection status: " + face_status);

    client.print("--frame\r\n");
    client.print("Content-Type: image/jpeg\r\n");
    client.print("Content-Length: " + String(frame->size()) + "\r\n\r\n");
    frame->writeTo(client);
    client.print("\r\n");
    delay(30); // ~30fps
    if (!client.connected()) break;
  }
}

// Softmax implementation
void softmax(float* z, int rows, int cols, float* output) {
  for (int i = 0; i < rows; i++) {
    float max_val = z[i * cols];
    for (int j = 1; j < cols; j++) {
      if (z[i * cols + j] > max_val) max_val = z[i * cols + j];
    }
    float sum = 0.0;
    for (int j = 0; j < cols; j++) {
      output[i * cols + j] = exp(z[i * cols + j] - max_val);
      sum += output[i * cols + j];
    }
    for (int j = 0; j < cols; j++) {
      output[i * cols + j] /= sum;
    }
  }
}

// Distance to bounding box
void distance2bbox(float* points, float* distance, int num_points, float* bboxes, int max_width, int max_height) {
  for (int i = 0; i < num_points; i++) {
    bboxes[i * 4 + 0] = points[i * 2 + 0] - distance[i * 4 + 0];
    bboxes[i * 4 + 1] = points[i * 2 + 1] - distance[i * 4 + 1];
    bboxes[i * 4 + 2] = points[i * 2 + 0] + distance[i * 4 + 2];
    bboxes[i * 4 + 3] = points[i * 2 + 1] + distance[i * 4 + 3];
    if (max_width > 0 && max_height > 0) {
      bboxes[i * 4 + 0] = max(0.0f, min((float)max_width, bboxes[i * 4 + 0]));
      bboxes[i * 4 + 1] = max(0.0f, min((float)max_height, bboxes[i * 4 + 1]));
      bboxes[i * 4 + 2] = max(0.0f, min((float)max_width, bboxes[i * 4 + 2]));
      bboxes[i * 4 + 3] = max(0.0f, min((float)max_height, bboxes[i * 4 + 3]));
    }
  }
}

// Distance to keypoints
void distance2kps(float* points, float* distance, int num_points, float* kpss, int max_width, int max_height) {
  for (int i = 0; i < num_points; i++) {
    for (int j = 0; j < 10; j += 2) { // Assuming 5 keypoints
      kpss[i * 10 + j] = points[i * 2 + 0] + distance[i * 10 + j];
      kpss[i * 10 + j + 1] = points[i * 2 + 1] + distance[i * 10 + j + 1];
      if (max_width > 0 && max_height > 0) {
        kpss[i * 10 + j] = max(0.0f, min((float)max_width, kpss[i * 10 + j]));
        kpss[i * 10 + j + 1] = max(0.0f, min((float)max_height, kpss[i * 10 + j + 1]));
      }
    }
  }
}

// NMS implementation
void nms(float* dets, int num_dets, float thresh, int* keep, int& keep_count) {
  float* x1 = dets;
  float* y1 = dets + 1;
  float* x2 = dets + 2;
  float* y2 = dets + 3;
  float* scores = dets + 4;
  float* areas = new float[num_dets];
  int* order = new int[num_dets];
  keep_count = 0;

  for (int i = 0; i < num_dets; i++) {
    areas[i] = (x2[i] - x1[i] + 1) * (y2[i] - y1[i] + 1);
    order[i] = i;
  }

  // Sort by scores (descending)
  for (int i = 0; i < num_dets - 1; i++) {
    for (int j = i + 1; j < num_dets; j++) {
      if (scores[order[i]] < scores[order[j]]) {
        int temp = order[i];
        order[i] = order[j];
        order[j] = temp;
      }
    }
  }

  while (order[0] < num_dets) {
    int i = order[0];
    keep[keep_count++] = i;
    for (int j = 1; j < num_dets; j++) {
      int k = order[j];
      if (k >= num_dets) continue;
      float xx1 = max(x1[i], x1[k]);
      float yy1 = max(y1[i], y1[k]);
      float xx2 = min(x2[i], x2[k]);
      float yy2 = min(y2[i], y2[k]);
      float w = max(0.0f, xx2 - xx1 + 1);
      float h = max(0.0f, yy2 - yy1 + 1);
      float inter = w * h;
      float ovr = inter / (areas[i] + areas[k] - inter);
      if (ovr <= thresh) {
        order[j - (num_dets - keep_count)] = order[j];
      } else {
        order[j] = num_dets;
      }
    }
    num_dets--;
  }
  delete[] areas;
  delete[] order;
}

// Face detection
bool runFaceDetection(std::shared_ptr<esp32cam::Frame> frame) {
  // Preprocess image
  int width = frame->getWidth();
  int height = frame->getHeight();
  uint8_t* rgb = new uint8_t[width * height * 3];
  // Convert JPEG to RGB (simplified, assumes frame is RGB for now)
  // Note: Actual JPEG decoding may require external library or preprocessing
  for (size_t i = 0; i < frame->size(); i += 3) {
    rgb[i] = frame->data()[i];
    rgb[i + 1] = frame->data()[i + 1];
    rgb[i + 2] = frame->data()[i + 2];
  }

  // Resize to model input size (320x320)
  uint8_t* resized = new uint8_t[input_size[0] * input_size[1] * 3];
  // Simple resize (bilinear interpolation can be added if needed)
  float scale_x = (float)width / input_size[0];
  float scale_y = (float)height / input_size[1];
  for (int y = 0; y < input_size[1]; y++) {
    for (int x = 0; x < input_size[0]; x++) {
      int src_x = (int)(x * scale_x);
      int src_y = (int)(y * scale_y);
      int src_idx = (src_y * width + src_x) * 3;
      int dst_idx = (y * input_size[0] + x) * 3;
      resized[dst_idx] = rgb[src_idx];
      resized[dst_idx + 1] = rgb[src_idx + 1];
      resized[dst_idx + 2] = rgb[src_idx + 2];
    }
  }

  // Normalize image (mean=127.5, std=128)
  float* input_data = input->data.f;
  for (int i = 0; i < input_size[0] * input_size[1] * 3; i++) {
    input_data[i] = (resized[i] - 127.5) / 128.0;
  }

  // Run inference
  interpreter->Invoke();

  // Post-process outputs
  float* scores_list[3];
  float* bboxes_list[3];
  float* kpss_list[3];
  int num_points = input_size[0] * input_size[1] / (feat_stride_fpn[0] * feat_stride_fpn[0]) * num_anchors;
  float* anchor_centers = new float[num_points * 2];
  for (int idx = 0; idx < fmc; idx++) {
    int stride = feat_stride_fpn[idx];
    int height = input_size[1] / stride;
    int width = input_size[0] / stride;
    scores_list[idx] = new float[height * width * num_anchors];
    bboxes_list[idx] = new float[height * width * num_anchors * 4];
    if (use_kps) {
      kpss_list[idx] = new float[height * width * num_anchors * 10]; // 5 keypoints
    }
    // Generate anchor centers
    for (int i = 0; i < height; i++) {
      for (int j = 0; j < width; j++) {
        int anchor_idx = (i * width + j) * num_anchors * 2;
        anchor_centers[anchor_idx] = j * stride;
        anchor_centers[anchor_idx + 1] = i * stride;
        if (num_anchors > 1) {
          anchor_centers[anchor_idx + 2] = j * stride;
          anchor_centers[anchor_idx + 3] = i * stride;
        }
      }
    }
    // Assume outputs are in order: scores, bboxes, kps
    TfLiteTensor* scores_tensor = interpreter->output(idx);
    TfLiteTensor* bboxes_tensor = interpreter->output(idx + fmc);
    softmax(scores_tensor->data.f, height * width * num_anchors, 2, scores_list[idx]);
    for (int i = 0; i < height * width * num_anchors; i++) {
      for (int j = 0; j < 4; j++) {
        bboxes_list[idx][i * 4 + j] = bboxes_tensor->data.f[i * 4 + j] * stride;
      }
    }
    if (use_kps) {
      TfLiteTensor* kps_tensor = interpreter->output(idx + fmc * 2);
      for (int i = 0; i < height * width * num_anchors; i++) {
        for (int j = 0; j < 10; j++) {
          kpss_list[idx][i * 10 + j] = kps_tensor->data.f[i * 10 + j] * stride;
        }
      }
    }
  }

  // Combine detections
  int total_dets = 0;
  for (int idx = 0; idx < fmc; idx++) {
    int height = input_size[1] / feat_stride_fpn[idx];
    int width = input_size[0] / feat_stride_fpn[idx];
    for (int i = 0; i < height * width * num_anchors; i++) {
      if (scores_list[idx][i] >= det_thresh) total_dets++;
    }
  }

  float* dets = new float[total_dets * 5];
  int det_idx = 0;
  for (int idx = 0; idx < fmc; idx++) {
    int height = input_size[1] / feat_stride_fpn[idx];
    int width = input_size[0] / feat_stride_fpn[idx];
    float* bboxes = new float[height * width * num_anchors * 4];
    distance2bbox(anchor_centers, bboxes_list[idx], height * width * num_anchors, bboxes, input_size[0], input_size[1]);
    for (int i = 0; i < height * width * num_anchors; i++) {
      if (scores_list[idx][i] >= det_thresh) {
        dets[det_idx * 5 + 0] = bboxes[i * 4 + 0];
        dets[det_idx * 5 + 1] = bboxes[i * 4 + 1];
        dets[det_idx * 5 + 2] = bboxes[i * 4 + 2];
        dets[det_idx * 5 + 3] = bboxes[i * 4 + 3];
        dets[det_idx * 5 + 4] = scores_list[idx][i];
        det_idx++;
      }
    }
    delete[] bboxes;
  }

  // NMS
  int* keep = new int[total_dets];
  int keep_count = 0;
  nms(dets, total_dets, nms_thresh, keep, keep_count);

  bool face_detected = keep_count > 0;

  // Cleanup
  for (int idx = 0; idx < fmc; idx++) {
    delete[] scores_list[idx];
    delete[] bboxes_list[idx];
    if (use_kps) delete[] kpss_list[idx];
  }
  delete[] anchor_centers;
  delete[] dets;
  delete[] keep;
  delete[] rgb;
  delete[] resized;

  return face_detected;
}

void setup() {
  Serial.begin(115200);
  Serial.println();

  // Initialize camera
  {
    using namespace esp32cam;
    Config cfg;
    cfg.setPins(pins::AiThinker);
    cfg.setResolution(loRes); // Use low resolution for faster processing
    cfg.setBufferCount(2);
    cfg.setJpeg(80);
    bool ok = Camera.begin(cfg);
    Serial.println(ok ? "CAMERA OK" : "CAMERA FAIL");
  }

  // Initialize WiFi
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  Serial.print("http://");
  Serial.println(WiFi.localIP());
  Serial.println("  /cam-lo.jpg");
  Serial.println("  /cam-hi.jpg");
  Serial.println("  /cam-mid.jpg");
  Serial.println("  /stream");

  // Initialize MQTT
  espClient.setInsecure();
  client.setServer(mqtt_server, mqtt_port);
  reconnect();

  // Initialize TFLite Micro
  model = tflite::GetModel(g_model_data);
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    Serial.println("Model schema version mismatch");
    return;
  }
  tensor_arena = new uint8_t[kTensorArenaSize];
  interpreter = new tflite::MicroInterpreter(model, resolver, tensor_arena, kTensorArenaSize, &micro_error_reporter);
  interpreter->AllocateTensors();
  input = interpreter->input(0);
  output = interpreter->output(0);

  // Setup server
  server.on("/cam-lo.jpg", handleJpgLo);
  server.on("/cam-hi.jpg", handleJpgHi);
  server.on("/cam-mid.jpg", handleJpgMid);
  server.on("/stream", handleStream);
  server.begin();
}

void loop() {
  client.loop();
  if (!client.connected()) {
    reconnect();
  }
  server.handleClient();
}