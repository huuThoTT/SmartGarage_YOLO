SmartGarage – YOLO-Based Smart Parking Detection

SmartGarage is a computer vision project that uses the YOLO (You Only Look Once) object detection model to detect vehicles and support smart parking management.
The system can process images, videos, or live camera streams to identify vehicles in a garage environment.

Features
- Real-time vehicle detection using YOLO
- Support for image, video, and webcam input
- Fast and accurate object detection
- Scalable for smart parking applications

Technologies
Python, YOLO (Ultralytics), PyTorch, OpenCV, NumPy

Installation
git clone https://github.com/huuThoTT/SmartGarage_YOLO.git
cd SmartGarage_YOLO
pip install -r requirements.txt

Run Detection
python detect.py --source 0

Model Training
yolo detect train data=dataset.yaml model=yolov8n.pt epochs=50 imgsz=640

Author
Tho Huu
https://github.com/huuThoTT
