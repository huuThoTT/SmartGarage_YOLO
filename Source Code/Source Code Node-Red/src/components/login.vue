<template>
  <div class="login-page">
    <div class="container">
      <div class="row">
        <div class="col-lg-4 col-md-6 col-sm-8 mx-auto">
          <div class="card login">
            <h3 class="login-title">{{ showSignUpForm ? 'Sign Up' : 'Sign In' }}</h3>
            <p class="text-muted subtitle">Car system</p>
            <!-- Form đăng nhập -->
            <form v-if="!showSignUpForm" class="form-group text-center" novalidate>
              <input v-model="postBody.license_plate" type="text" class="form-control input-field"
                placeholder="License plate" maxlength="12" required />
              <input v-model="postBody.password" type="password" class="form-control input-field" placeholder="Password"
                maxlength="16" required />
              <button type="button" class="btn btn-info eon-btn" @click="login" style="width: 100%;">Log In</button>
              <div class="mt-3">
                <button type="button" class="btn-link text-info text-center" @click="toggleSignUpForm">
                  Sign Up
                </button>
              </div>
            </form>

            <!-- Form đăng ký -->
            <form v-if="showSignUpForm" class="form-group text-center" novalidate>
              <input v-model="postBody.license_plate" type="text" class="form-control input-field"
                placeholder="License plate" maxlength="12" required />
              <input v-model="postBody.password" type="password" class="form-control input-field" placeholder="Password"
                maxlength="16" required />
              <input v-model="postBody.confirmPassword" type="password" class="form-control input-field" placeholder="Confirm Password"
                maxlength="16" required />
              <button type="button" class="btn btn-info eon-btn" @click="signUp" style="width: 100%;">Sign Up</button>
              <div class="mt-3">
                <button type="button" class="btn-link text-info text-center" @click="toggleSignUpForm">
                  Already have an account? Log In
                </button>
              </div>
            </form>

            <b-alert v-show="displayError" variant="danger" show class="error-msg">
              {{ errormessage }}
            </b-alert>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script>
module.exports = {
  props: ["keys"],
  data() {
    return {
      showSignUpForm: false,  // Trạng thái điều khiển việc hiển thị form đăng ký
      postBody: { 
        license_plate: "", 
        password: "", 
        confirmPassword: "" 
      },
      errors: [],
      errormessage: "",
    };
  },
  computed: {
    displayError() {
      return this.errormessage !== "";
    },
  },
  methods: {
    toggleSignUpForm() {
      this.showSignUpForm = !this.showSignUpForm;  // Chuyển đổi giữa form đăng nhập và đăng ký
    },
    login() {
      this.errormessage = "";
      if (this.postBody.license_plate !== '' && this.postBody.password !== '') {
        axios
          .post("/tuts/login", {
            license_plate: this.postBody.license_plate,
            password: this.postBody.password,
          })
          .then((res) => {
            if (res.data.length > 0 && res.data[0].id !== "") {
              this.postBody.license_plate = "";
              this.postBody.password = "";
              this.keys.setToken(res.data[0]);
              this.keys.loginSuccess();
              this.keys.user.setUser(res.data[0]);
            } else {
              this.errormessage = "Incorrect license plate or Password.";
            }
          })
          .catch(() => {
            this.errormessage = "An error occurred. Please try again.";
          });
      }
    },
    signUp() {
      this.errormessage = "";
      if (this.postBody.password !== this.postBody.confirmPassword) {
        this.errormessage = "Passwords do not match.";
        return;
      }
      if (this.postBody.license_plate !== '' && this.postBody.password !== '') {
        // Thực hiện đăng ký tại đây
        axios
          .post("/tuts/signup", {
            license_plate: this.postBody.license_plate,
            password: this.postBody.password,
            token: MD5(this.postBody.password).toString()
          })
          .then((res) => {
            console.log(res)
            if (res.status === 200) {
              localStorage.setItem("password", this.postBody.password);
              this.toggleSignUpForm();  // Chuyển về trang login sau khi đăng ký thành công
            } else {
              this.errormessage = "Error registering account.";
            }
          })
          .catch(() => {
            this.errormessage = "An error occurred. Please try again.";
          });
      }
    },
  },
};
</script>

<style scoped>
/* General Page Styling */
.login-page {
  display: flex;
  align-items: center;
  justify-content: center;
  height: 100vh;
  background: linear-gradient(135deg, #0c738d, #2d89b9);
  font-family: "Arial", sans-serif;
}

/* Card Styling */
.card {
  padding: 25px 20px;
  border-radius: 10px;
  box-shadow: 0 4px 15px rgba(0, 0, 0, 0.2);
  background: #ffffff;
  margin-top: 10%;
}

/* Titles and Text */
.login-title {
  text-align: center;
  font-weight: bold;
  margin-bottom: 15px;
  color: #0c738d;
}

.subtitle {
  font-size: 18px;
  text-align: center;
  margin-bottom: 20px;
  color: #6c757d;
}

.footer-text {
  font-size: 14px;
  text-align: center;
  margin-top: 20px;
  color: #adb5bd;
}

/* Input Fields */
.input-field {
  margin-top: 10px;
  margin-bottom: 15px;
  padding: 10px;
  border: 1px solid #ddd;
  border-radius: 5px;
  transition: border 0.3s ease-in-out, box-shadow 0.3s ease-in-out;
}

.input-field:focus {
  border-color: #0c738d;
  box-shadow: 0 0 8px rgba(12, 115, 141, 0.2);
  outline: none;
}

/* Button Styling */
.eon-btn {
  background-color: #0c738d;
  color: #fff;
  padding: 10px;
  width: 100%;
  border: none;
  border-radius: 5px;
  font-size: 16px;
  font-weight: bold;
  cursor: pointer;
  transition: background-color 0.3s ease-in-out, transform 0.2s ease-in-out;
}

.eon-btn:hover {
  background-color: #095c72;
  transform: scale(1.02);
}

.eon-btn:focus {
  outline: none;
}

/* Error Message Styling */
.error-msg {
  margin-top: 15px;
  text-align: center;
  font-size: 14px;
  font-weight: bold;
}

/* Responsive Design */
@media (max-width: 768px) {
  .card {
    margin-top: 20%;
  }
}
</style>
