<!-- <template>
    <div class="SignUp-page">
      <div class="container">
        <div class="row">
          <div class="col-lg-4 col-md-6 col-sm-8 mx-auto">
            <div class="card signup">
              <h3 class="signup-title">Sign Up</h3>
              <p class="text-muted subtitle">Car system</p>
              <form class="form-group text-center" novalidate>
                <input v-model="postBody.license_plate" type="text" class="form-control input-field"
                  placeholder="License plate" maxlength="12" required />
                <input v-model="postBody.password" type="password" class="form-control input-field" placeholder="Password"
                  maxlength="16" required />
                <button type="button" class="btn btn-info eon-btn" @click="signup" style="width: 100%;">
                  Sign Up
                </button>
                <b-alert v-show="displayError" variant="danger" show class="error-msg">
                  {{ errormessage }}
                </b-alert>
                <!-- <p class="footer-text">2023.05.25.01</p> -->
              </form>
  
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
        postBody: { license_plate: "", password: "" },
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
      signup() {
        console.log(this.postBody.password)
        localStorage.setItem("password", this.postBody.password)
        var self = this;
        var password = MD5(this.postBody.password).toString();
        console.log(password)
        this.errormessage = "";
        if (this.postBody.license_plate !== '' && this.postBody.password !== '') {
          axios
            .post("/tuts/signup", {
              license_plate: this.postBody.license_plate,
              password: password,
            })
            .then((res) => {
              console.log(res)
              if (res.data.length > 0) {
                if (res.data[0].id !== "") {
                  this.postBody.license_plate = "";
                  this.postBody.password = "";
                  this.keys.setToken(res.data[0]);
                  this.keys.signupSuccess();
                  this.keys.user.setUser(res.data[0]);
                  console.log(res.data[0])
                } else {
                  this.errormessage = "Incorrect license plate or Password.";
                }
              } else {
                this.errormessage = "Incorrect license plate or Password.";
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
  .signup-page {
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
  .signup-title {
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
   -->