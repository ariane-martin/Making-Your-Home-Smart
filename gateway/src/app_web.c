#include <string.h>
#include "app_web.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_http_server.h"

#define TAG "app.web"


static const char *HTML_FORM =
"<!DOCTYPE html>"
"<html lang='en'>"
"<head>"
"<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
"<meta charset='UTF-8'>"
"<title>Psyduck Home</title>"
"<style>"
"*{box-sizing:border-box;}"
"body{margin:0;padding:25px 16px;font-family:Arial,sans-serif;"
"background:#fff9e9;color:#55452e;text-align:center;}"
".container{max-width:480px;margin:25px auto;}"
".header{background:#ffdf75;padding:25px 15px;border-radius:24px;"
"box-shadow:0 5px 12px #d9c58b;}"
".duck{font-size:75px;margin:5px;}"
"h1{margin:5px 0;font-size:29px;color:#72501c;}"
".subtitle{font-size:14px;color:#806a43;}"
".card{background:white;margin-top:20px;padding:24px 18px;"
"border-radius:22px;box-shadow:0 4px 12px #e9dfc8;}"
".card h2{margin-top:0;color:#8b671f;}"
".status{background:#fff4cb;padding:13px;border-radius:14px;"
"margin:15px 0;font-size:14px;}"
".buttons{display:flex;gap:12px;margin-top:20px;}"
"button{flex:1;border:0;border-radius:14px;padding:16px 8px;"
"font-size:17px;font-weight:bold;cursor:pointer;}"
".on{background:#f6c94e;color:#604313;}"
".off{background:#dcebf5;color:#36566b;}"
".footer{font-size:12px;color:#9b8969;margin-top:22px;}"
"</style>"
"</head>"
"<body>"
"<div class='container'>"
"<div class='header'>"
"<div class='duck'>🦆</div>"
"<h1>Psyduck Home</h1>"
"<div class='subtitle'>Your little smart home control center</div>"
"</div>"
"<div class='card'>"
"<h2>💛 Relay Control</h2>"
"<p>Hey! What should Psyduck do?</p>"
"<div class='status'>"
"Use the buttons below to control your smart switch."
"</div>"
"<form action='/' method='post'>"
"<div class='buttons'>"
"<button class='on' type='submit' name='switch_state' value='ON'>"
"☀️ TURN ON</button>"
"<button class='off' type='submit' name='switch_state' value='OFF'>"
"🌙 TURN OFF</button>"
"</div>"
"</form>"
"</div>"
"<div class='card'>"
"<h2>🏡 How It Works</h2>"
"<p>🌞 <b>Light Sensor</b><br>Detects darkness and brightness.</p>"
"<p>💡 <b>Switch Node</b><br>Controls the relay.</p>"
"<p>📡 <b>Gateway</b><br>Connects Wi-Fi and BLE Mesh.</p>"
"</div>"
"<div class='footer'>"
"Made with 💛 and a little confusion from Psyduck!"
"<br>BCA152 Smart Home Project"
"</div>"
"</div>"
"</body>"
"</html>";


static set_switch_f set_sw = NULL;

void appweb_init(set_switch_f f)
{
    set_sw = f;
}

static esp_err_t handle_http_get(httpd_req_t *req)
{
    return httpd_resp_send(req, HTML_FORM, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t handle_http_post(httpd_req_t *req)
{
    char content[100];
    if (httpd_req_recv(req, content, req->content_len) <= 0)
    {
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "%.*s", req->content_len, content);
    content[req->content_len] = 0;
    char *val = strchr(content, '=');
    if (set_sw)
    {
        set_sw(!strcmp(val + 1, "ON"));
    }

    return httpd_resp_send(req, HTML_FORM, HTTPD_RESP_USE_STRLEN);
}

void appweb_start_server(void)
{
    httpd_uri_t uri_get = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = handle_http_get,
        .user_ctx = NULL};

    httpd_uri_t uri_post = {
        .uri = "/",
        .method = HTTP_POST,
        .handler = handle_http_post,
        .user_ctx = NULL};

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) == ESP_OK)
    {
        httpd_register_uri_handler(server, &uri_get);
        httpd_register_uri_handler(server, &uri_post);
    }
}
