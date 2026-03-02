<template>
    <div class="vehicle-search-container">
        <b-row class="mb-3 justify-content-center">
            <b-col cols="8">
                <b-form-input v-model="licensePlate" placeholder="PLease enter the licenst plate..."
                    class="custom-input"></b-form-input>
            </b-col>
            <b-col cols="4">
                <b-button variant="primary" @click="searchVehicleInfo" class="custom-button">
                    Search
                </b-button>
            </b-col>
        </b-row>

        <b-card v-if="vehicleInfo" class="mt-3 custom-card">
            <!-- Tiêu đề và thông tin xe -->
            <h5 class="card-title">Car information:</h5>
            <p><strong>Owner:</strong> {{ vehicleInfo.first_name }}</p>
            <p><strong>Vehicle type:</strong> {{ vehicleInfo.vehicle_type }}</p>
            <p><strong>Vehicle Color:</strong> {{ vehicleInfo.color }}</p>

            <!-- Lịch sử ra vào -->
            <h5 class="card-title mt-4">Entry and Exit History:</h5>
            <b-table striped hover :items="history" :fields="historyFields" class="mt-3">
                <!-- Tùy chỉnh cách hiển thị cột Entry Time -->
                <template #cell(entry_time)="data">
                    {{ new Date(data.value).toLocaleString() }}
                </template>
                <!-- Tùy chỉnh cách hiển thị cột Exit Time -->
                <template #cell(exit_time)="data">
                    {{ data.value ? new Date(data.value).toLocaleString() : 'Still inside' }}
                </template>
            </b-table>
        </b-card>


        <b-alert v-else-if="error" variant="danger" class="mt-3 custom-alert" dismissible>
            {{ error }}
        </b-alert>
    </div>
</template>

<style scoped>
.vehicle-search-container {
    padding: 20px;
    background-color: #f8f9fa;
    /* Nhẹ nhàng */
    border-radius: 8px;
    box-shadow: 0 4px 6px rgba(0, 0, 0, 0.1);
}

.custom-input {
    border-radius: 25px;
    padding: 10px 15px;
    border: 1px solid #ced4da;
    transition: border-color 0.3s ease, box-shadow 0.3s ease;
}

.custom-input:focus {
    border-color: #007bff;
    box-shadow: 0 0 4px rgba(0, 123, 255, 0.5);
}

.custom-button {
    width: 100%;
    font-weight: bold;
    border-radius: 25px;
}

.custom-card {
    background-color: #ffffff;
    border-radius: 12px;
    box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1);
    padding: 15px;
}

.card-title {
    font-size: 1.25rem;
    margin-bottom: 10px;
    color: #007bff;
}

.custom-alert {
    border-radius: 8px;
    font-weight: bold;
    box-shadow: 0 2px 4px rgba(220, 53, 69, 0.1);
}

.custom-card .b-table {
    border-radius: 8px;
    overflow: hidden;
    box-shadow: 0 2px 6px rgba(0, 0, 0, 0.1);
}

.custom-card .b-table th {
    background-color: #f1f3f5;
    font-weight: bold;
}
</style>


<script>


module.exports = {
    data() {
        return {
            licensePlate: "", // Dữ liệu biển số xe nhập vào
            vehicleInfo: null, // Thông tin xe nhận được từ backend
            error: null, // Thông báo lỗi
            history: [], // Danh sách lịch sử ra vào xe
            historyFields: [
                { key: 'entry_time', label: 'Entry Time' }, // Thời gian vào
                { key: 'exit_time', label: 'Exit Time' },   // Thời gian ra
                { key: 'amount', label: 'Amount (VND)' },   // Số tiền tính toán
            ],

        };
    },
    methods: {
        calculateAmount(entryTime, exitTime) {
            if (!exitTime) return "Still inside"; // Xe vẫn còn ở trong bãi

            // Giá mỗi giờ (ví dụ: 10,000 VND/giờ)
            const ratePerHour = 10000;

            // Chuyển đổi thời gian từ chuỗi thành đối tượng Date
            const entry = new Date(entryTime);
            const exit = new Date(exitTime);

            // Tính thời gian ở bãi (đơn vị giờ)
            const durationInHours = Math.ceil((exit - entry) / (1000 * 60 * 60)); // Làm tròn lên
            return durationInHours * ratePerHour;
        },

        async searchVehicleInfo() {
            if (!this.licensePlate) {
                this.error = "Vui lòng nhập biển số xe!";
                this.vehicleInfo = null;
                return;
            }

            try {
                this.error = null;

                const param = { license_plate: this.licensePlate };

                // Gửi yêu cầu đến API
                const response = await axios.post(`/tuts/vehicle_info`, param);
                const vehicle_history = await axios.post('/tuts/vehicle_history', param);

                if (response.status === 200) {
                    this.vehicleInfo = response.data[0]; // Gán thông tin xe
                } else {
                    this.error = response.data.message || "Không tìm thấy thông tin xe!";
                    this.vehicleInfo = null;
                }

                if (vehicle_history.status === 200) {
                    // Tính toán số tiền cho mỗi lịch sử ra vào
                    this.history = vehicle_history.data.map(item => ({
                        ...item,
                        amount: this.calculateAmount(item.entry_time, item.exit_time),
                    }));
                } else {
                    this.error = vehicle_history.data.message || "Không tìm thấy thông tin xe!";
                    this.vehicleInfo = null;
                }
            } catch (err) {
                console.error(err);
                this.error = "Đã xảy ra lỗi khi tìm kiếm. Vui lòng thử lại!";
                this.vehicleInfo = null;
            }
        },
    },
};
</script>
