<template>
    <b-row style="margin-top:5%;margin-left:5%;margin-right:5%;">
        <b-col cols="12" class="mb-4">
            <b-button variant="primary" @click="showMonthlyReport">Monthly Report</b-button>
            <b-button variant="secondary" @click="showWeeklyReport">Weekly Report</b-button>
        </b-col>
        <b-col cols="9">
            <canvas ref="mycanvas" width="850" height="450"></canvas>
        </b-col>
        <!-- <b-col cols="3">
            <canvas ref="mycanvas2"></canvas>
        </b-col> -->
    </b-row>
</template>

<style scoped></style>
<script>
module.exports = {
    data() {
        return {
            monthlyData: {
                entry: [120, 140, 150, 160, 170, 230, 240, 200, 210, 220, 180, 190],
                exit: [110, 130, 140, 150, 160, 220, 230, 190, 200, 210, 170, 180],
            },
            weeklyData: {
                entry: [20, 25, 30, 15, 40, 35, 50], // Dữ liệu mẫu: xe vào theo từng ngày
                exit: [15, 20, 25, 10, 35, 30, 45], // Dữ liệu mẫu: xe ra theo từng ngày
            },
            currentView: 'monthly', // Chế độ hiển thị hiện tại (monthly/weekly)
            chartInstance: null, // Lưu trữ biểu đồ hiện tại
        };
    },
    mounted() {
        this.createChart(this.monthlyData);
    },
    methods: {
        showMonthlyReport() {
            this.currentView = 'monthly';
            this.createChart(this.monthlyData);
        },
        showWeeklyReport() {
            this.currentView = 'weekly';
            this.createChart(this.weeklyData);
        },
        createChart(data) {
            // Nếu đã có biểu đồ, phá hủy nó trước
            if (this.chartInstance) {
                this.chartInstance.destroy();
            }

            // Lấy nhãn tương ứng với chế độ hiển thị
            const labels =
                this.currentView === 'monthly'
                    ? [
                        'January',
                        'February',
                        'March',
                        'April',
                        'May',
                        'June',
                        'July',
                        'August',
                        'September',
                        'October',
                        'November',
                        'December',
                    ]
                    : ['Monday', 'Tuesday', 'Wednesday', 'Thursday', 'Friday', 'Saturday', 'Sunday'];

            // Tạo biểu đồ mới
            var context = this.$refs['mycanvas'].getContext('2d');
            this.chartInstance = new Chart(context, {
                type: 'bar',
                data: {
                    labels: labels,
                    datasets: [
                        {
                            label: 'Entries',
                            backgroundColor: '#4caf50',
                            data: data.entry,
                        },
                        {
                            label: 'Exits',
                            backgroundColor: '#f44336',
                            data: data.exit,
                        },
                    ],
                },
                options: {
                    plugins: {
                        title: {
                            display: true,
                            text:
                                this.currentView === 'monthly'
                                    ? 'Monthly Vehicle Entries and Exits'
                                    : 'Weekly Vehicle Entries and Exits',
                        },
                    },
                },
            });
        },
    },
};

</script>
