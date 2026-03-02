<template>
 <b-navbar toggleable="lg" type="dark" variant="info">
    <b-navbar-brand href="#">Car System</b-navbar-brand>

    <b-navbar-toggle target="nav-collapse" v-show="keys.islogged"></b-navbar-toggle>

    <b-collapse id="nav-collapse" is-nav>
      <b-navbar-nav v-show="keys.islogged">
        <b-nav-item href="#" to="/home">Home</b-nav-item>
        <b-nav-item href="#" to="/info">Info</b-nav-item>
        <b-nav-item href="#" to="/history">History</b-nav-item>
        <b-nav-item href="#" to="/chart">Chart</b-nav-item>
        <b-nav-item href="#" to="/iot">MQTT</b-nav-item>
        <b-nav-item href="#" to="/search">Search</b-nav-item>
        <b-nav-item href="#" to="/map">Map</b-nav-item>
        <b-nav-item href="#" to="/live">Watch Live</b-nav-item>
      </b-navbar-nav>
      <b-navbar-nav class="ml-auto" v-show="keys.islogged">
        <b-nav-item-dropdown right v-show="keys.islogged">
          <template #button-content>
             <em>
              <b-avatar :src="keys.avatar" size="1.8rem"></b-avatar> {{keys.user_name}}
            </em>
          </template>
          <b-dropdown-item href="#" @click="keys.performLogout()">Sign Out</b-dropdown-item>
        </b-nav-item-dropdown>
      </b-navbar-nav>
    </b-collapse>
  </b-navbar>
</template>
<style scoped>
</style>
<script>
module.exports = {
    props: ['keys'],
    data() {
        return {};
    },
    mounted() {},
    methods: {
      goToInfo() {
        this.$router.push('/info');
      }
    }, 
}
</script>