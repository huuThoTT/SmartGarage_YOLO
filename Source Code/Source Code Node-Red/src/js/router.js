const Home = httpVueLoader('./components/subcomponents/home.vue');
const Info = httpVueLoader('./components/subcomponents/form.vue');
const History = httpVueLoader('./components/subcomponents/table.vue');
const Chart = httpVueLoader('./components/subcomponents/chart.vue');
const IoT = httpVueLoader('./components/subcomponents/monitoring.vue');
const Signup = httpVueLoader('./components/signup.vue');
const Search = httpVueLoader('./components/subcomponents/search.vue')
const Map = httpVueLoader('./components/subcomponents/map.vue')
const Live = httpVueLoader('./components/subcomponents/live.vue');
export default {

    routes: [
        {
            path: '/',
            name: 'HomeRoot',
            component: Home
        },
        {
            path:'/home',
            name:'Home',
            component: Home
        },
        {
            path:'/info',
            name:'Info',
            component: Info
        },
        {
            path:'/history',
            name:'History',
            component: History
        },
        {
            path:'/chart',
            name:'Chart',
            component: Chart
        },
        {
            path: '/iot',
            name: 'MQTT',
            component: IoT
        },
        {
            path: '/signup',
            name: 'Signup',
            component: Signup
        },
        {
            path: '/search',
            name: 'Search',
            component: Search
        },
        {
            path: '/map',
            name: 'Map',
            component: Map
        },
        {
            path: '/live',
            name: 'Live',
            component: Live
        },
    ],
};