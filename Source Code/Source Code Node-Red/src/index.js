// src/index.js
import router from './js/router.js';

const routerInstance = new VueRouter({
    routes: router.routes,
    mode: 'hash', // Đổi từ 'history' sang 'hash'
    base: '/sample'
});

const app1 = new Vue({
    el: '#app',
    router: routerInstance, // Use the router instance
    components: {
        'mycomponent': httpVueLoader('./components/mycomponent.vue'),
        'myheader': httpVueLoader('./components/myheader.vue'),
        'mylogin': httpVueLoader('./components/login.vue'),
        'mysignup': httpVueLoader('./components/signup.vue')
    },
    data() {
        return {
            freshlogin: undefined,
            user: {
                islogged: false,
                avatar: '',
                user_id: undefined,
                isActive: undefined,
                user_code: undefined,
                user_name: undefined,
                loginSuccess: function() { this.islogged = true; },
                signupSuccess: function() { this.islogged = true; },
                performLogout: this.logoutUser,
                setUser: this.setUser,
                setToken: this.setToken,
            }
        };
    },
    computed: {},
    methods: {
        succesfulLogin() {
            this.user.islogged = true;
        },
        logoutUser() {
            this.user.islogged = false;
            localStorage.removeItem('token');
        },
        setUser(param) {
            this.user.islogged = true;
            this.user.id = param.id;
            this.user.license_plate = param.license_plate;
            this.user.avatar = param.avatar;
            this.user.isActive = param.isActive;
        },
        setToken(user) {
            var sessionID = user.token || user.id;
            localStorage.setItem('token', sessionID);
            localStorage.setItem('license_plate', user.license_plate);
            localStorage.setItem('role', user.role);
            localStorage.setItem('user_id', user.id);
            localStorage.setItem("servo1", "");
            localStorage.setItem("servo2", "");
            this.user.islogged = true;
            this.user.user_id = user.id;
            this.user.isActive = user.isActive;
            this.user.user_code = user.user_code;
            this.user.user_name = user.user_name || user.first_name;
            this.user.avatar = user.avatar;
        },
    },
    mounted: function () {
        this.$router.push('/home');
    },
});