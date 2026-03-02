<template>
    <div id="app" class="parking-container">
        <h1 class="parking-title">Parking Car</h1>
        <div class="parking-info">
            <p>
                current vehicles: <span>{{ currentCars }}</span> / <span>{{ capacity }}</span> vehicle</p>
        </div>
        <div class="parking-lot-wrapper">
            <div class="parking-lot-road"></div>
            <div class="parking-lot">
                <div v-for="(spot, index) in parkingSpots" :key="index"
                    :class="['parking-spot', spot.is_available ? 'available' : 'full']" @click="toggleSpot(index)">
                    <div class="spot-number">{{ index + 1 }}</div>
                    <div class="car" :class="{ 'parked': !spot.is_available }">
                        <div class="car-body"></div>
                        <div class="car-wheel left-wheel"></div>
                        <div class="car-wheel right-wheel"></div>
                    </div>
                </div>
            </div>
            <div class="parking-lot-road bottom-road"></div>
        </div>
    </div>
</template>

<script>
module.exports = {
    data() {
        return {
            parkingSpots: [],
            capacity: 2, // Danh sách chỗ đỗ xe
        };
    },
    mounted() {
        this.fetchParkingSlots();  // Lấy dữ liệu ban đầu
        this.startPolling();  // Bắt đầu polling
    },
    computed: {
        currentCars() {
            // Tính số xe hiện có trong bãi (spot không khả dụng)
            return this.parkingSpots.filter(spot => !spot.is_available).length;
        },
    },
    beforeUnmount() {
        clearInterval(this.pollingInterval);  // Dừng polling khi component bị hủy
    },

    methods: {
        fetchParkingSlots() {
            axios
                .get('/tuts/slots')
                .then(response => {
                    this.parkingSpots = response.data.map(spot => ({
                        id: spot.id,
                        is_available: spot.is_available === 1,
                    }));
                })
                .catch(error => {
                    console.error('Error fetching parking slots:', error);
                });
        },

        startPolling() {
            this.pollingInterval = setInterval(() => {
                this.fetchParkingSlots();  // Gọi API mỗi 5 giây (hoặc thời gian bạn chọn)
            }, 1000); // 5 giây
        },
    },
};
</script>

<style scoped>
.parking-container {
    background: #f0f4f8;
    min-height: 100vh;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    perspective: 1000px;
    font-family: 'Arial', sans-serif;
}

.parking-title {
    color: #2c3e50;
    font-size: 2.5rem;
    margin-bottom: 30px;
    text-shadow: 2px 2px 4px rgba(0, 0, 0, 0.1);
}

.parking-lot-wrapper {
    position: relative;
    width: 100%;
    max-width: 800px;
    display: flex;
    flex-direction: column;
    align-items: center;
}

.parking-lot-road {
    width: 100%;
    height: 50px;
    background: linear-gradient(90deg, #bdc3c7 0%, #2c3e50 50%, #bdc3c7 100%);
    border-top: 3px dashed white;
    border-bottom: 3px dashed white;
}

.bottom-road {
    transform: rotateX(70deg);
    transform-origin: top center;
    position: absolute;
    bottom: -100px;
    z-index: -1;
    opacity: 0.7;
}

.parking-lot {
    display: flex;
    justify-content: center;
    align-items: center;
    gap: 20px;
    transform: rotateX(50deg);
    background-color: #34495e;
    padding: 40px 20px 20px;
    border-radius: 10px;
    box-shadow: 0 10px 20px rgba(0, 0, 0, 0.2);
}

.parking-spot {
    width: 180px;
    height: 300px;
    background-color: #ecf0f1;
    border-radius: 10px;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    align-items: center;
    padding: 15px;
    transition: all 0.3s ease;
    position: relative;
    cursor: pointer;
    border: 2px solid #95a5a6;
}

.parking-spot.available {
    background-color: #2ecc71;
}

.parking-spot.full {
    background-color: #e74c3c;
}

.spot-number {
    font-size: 2rem;
    font-weight: bold;
    color: white;
    position: absolute;
    top: 10px;
    left: 10px;
}

.car {
    width: 120px;
    height: 80px;
    position: relative;
    transform: scale(0.7);
    opacity: 0.3;
    transition: all 0.3s ease;
}

.car-body {
    width: 120px;
    height: 40px;
    background-color: #3498db;
    position: absolute;
    bottom: 20px;
    border-radius: 10px;
}

.car-wheel {
    width: 30px;
    height: 30px;
    background-color: #2c3e50;
    border-radius: 50%;
    position: absolute;
    bottom: 0;
}

.left-wheel {
    left: 10px;
}

.right-wheel {
    right: 10px;
}

.car.parked {
    opacity: 1;
    transform: scale(1);
}

@media (max-width: 600px) {
    .parking-lot {
        flex-direction: column;
        transform: rotateX(0);
    }

    .parking-lot-road,
    .bottom-road {
        display: none;
    }
}

.parking-info {
    font-size: 1.5rem;
    color: #34495e;
    margin-bottom: 20px;
    text-align: center;
}
.parking-info span {
    font-weight: bold;
    color: #2ecc71;
}

</style>