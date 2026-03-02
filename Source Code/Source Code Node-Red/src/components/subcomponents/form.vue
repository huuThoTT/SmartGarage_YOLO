<template>
    <b-row style="margin-top:5%;margin-left:5%;margin-right:5%;">
        <b-col cols="8">
            <b-card bg-variant="light">
                <b-form-group label-cols-lg="3" label="Update information" label-size="lg"
                    label-class="font-weight-bold pt-0" class="mb-0">
                    <b-form-group label="First Name:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.first_name" placeholder="Enter your first name...">
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="Last Name:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.last_name" placeholder="Enter your Last name...">
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="Email:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.email" placeholder="Enter your email...">
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="Phone:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.phone" placeholder="Enter your phone number...">
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="Password:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.password" type="password" placeholder="Enter your password...">
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="Vehicle type:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.vehicle_type" placeholder="Enter your vehicle type...">
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="Vehicle color:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.color" placeholder="Enter your vehicle color...">
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="License Plate:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.license_plate" readonly>
                        </b-form-input>
                    </b-form-group>
                    <b-form-group label="Role:" label-cols-lg="3" label-align-sm="right">
                        <b-form-input v-model="form.role" readonly>
                        </b-form-input>
                    </b-form-group>

                    <b-button variant="info" style="float:right;" @click="updateInfo">Update information</b-button>
                </b-form-group>
            </b-card>
        </b-col>
    </b-row>
</template>

<style scoped></style>

<script>
module.exports = {
    data() {
        return {
            form: {
                first_name: '',
                last_name: '',
                email: '',
                license_plate: '',
                role: '',
                phone: '',
                password: '',
                vehicle_type: '',
                color: ''
            }
        };
    },
    mounted() {
        this.loadUserInfo();
    },
    methods: {
        loadUserInfo() {
            var self = this;
            var license_plate = localStorage.getItem("license_plate");

            axios.get('/tuts/get_user_info', {
                params: { license_plate }
            })
                .then(resp => {
                    console.log(resp);
                    if (resp.data.length > 0) {
                        self.form.first_name = resp.data[0].first_name || '';
                        self.form.last_name = resp.data[0].last_name || '';
                        self.form.email = resp.data[0].email || '';
                        self.form.license_plate = resp.data[0].license_plate || '';
                        self.form.role = resp.data[0].role || '';
                        self.form.phone = resp.data[0].phone || '';
                        self.form.password = ''; // Do not prefill password for security
                        self.form.vehicle_type = resp.data[0].vehicle_type || '';
                        self.form.color = resp.data[0].color || '';
                        localStorage.setItem("prev_color", resp.data[0].color);
                        localStorage.setItem("prev_type", resp.data[0].vehicle_type);
                    }
                })
                .catch(e => {
                    console.error("Failed to load user info:", e);
                });
        },

        updateInfo() {
            var self = this;
            var param = {
                first_name: this.form.first_name,
                last_name: this.form.last_name,
                email: this.form.email,
                phone: this.form.phone,
                password: this.form.password, // Send plain password
                license_plate: localStorage.getItem("license_plate")
            };

            console.log("Before cleaning:", param);

            // Remove null or undefined fields
            for (let key in param) {
                if (param[key] == null || param[key] === '') {
                    delete param[key];
                }
            }

            console.log("After cleaning:", param);

            // Update user info
            axios.put('/tuts/update_info', param)
                .then(resp => {
                    // Update vehicle info if necessary
                    if (this.form.color || this.form.vehicle_type) {
                        var vehicleParam = {
                            color: this.form.color,
                            vehicle_type: this.form.vehicle_type,
                            user_id: localStorage.getItem("user_id"),
                            license_plate: localStorage.getItem("license_plate")
                        };

                        if (!localStorage.getItem("prev_color") && !localStorage.getItem("prev_type")) {
                            axios.post('/tuts/vehicle', vehicleParam)
                                .then(() => {
                                    self.showNotification();
                                })
                                .catch(e => {
                                    console.error("Failed to add vehicle info:", e);
                                });
                        } else {
                            axios.post('/tuts/update_vehicle', vehicleParam)
                                .then(() => {
                                    self.showNotification();
                                })
                                .catch(e => {
                                    console.error("Failed to update vehicle info:", e);
                                });
                        }
                    } else {
                        self.showNotification();
                    }
                })
                .catch(e => {
                    console.error("Failed to update user info:", e);
                });
        },

        showNotification() {
            this.$bvModal.msgBoxOk('Data was submitted successfully', {
                title: 'Confirmation',
                size: 'sm',
                buttonSize: 'sm',
                okVariant: 'success',
                headerClass: 'p-2 border-bottom-0',
                footerClass: 'p-2 border-top-0',
                centered: true
            })
                .catch(err => {
                    console.error("Notification error:", err);
                });
        }
    }
}
</script>