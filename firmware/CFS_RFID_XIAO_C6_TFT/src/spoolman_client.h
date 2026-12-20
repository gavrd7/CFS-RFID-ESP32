#pragma once
#include <esp_http_client.h>
#include <time.h>
#include <atomic>
#include <esp_random.h>
#include "spoolman_roots.h"

namespace Spoolman {
struct Job {
  String url, payload, response;
  int status = 502;
  uint32_t started = 0;
  bool oversized = false;
};
static Job job;
// The web loop owns the job until task creation and again after publication.
static std::atomic<bool> busy{false};
static String ticket;

static bool validBase(const String &base) {
  int start = base.startsWith("https://") ? 8 : base.startsWith("http://") ? 7 : 0;
  if (!start || base.length() <= start || base.length() > 220 ||
      base.endsWith("/") || base.indexOf("..") >= 0) return false;
  bool path = false, port = false;
  for (unsigned i = start; i < base.length(); ++i) {
    char c = base[i];
    if (c == '/') {
      if (i == start || base[i-1] == ':') return false;
      path = true;
    } else if (!path && c == ':' && !port && i > start) {
      port = true;
    } else if (!path && port) {
      if (!isdigit((unsigned char)c)) return false;
    } else if (!isalnum((unsigned char)c) && c != '.' && c != '-' && c != '_') return false;
  }
  return !base.endsWith(":");
}

static bool validUid(const String &uid) {
  if (uid.length() != 8 && uid.length() != 14 && uid.length() != 20) return false;
  for (unsigned i = 0; i < uid.length(); ++i)
    if (!isxdigit((unsigned char)uid[i])) return false;
  return true;
}

// Construct API paths here. Never forward an arbitrary method, path or body.
static bool prepare(String base, String op, String uid, String id, const String &latest) {
  if (!validBase(base)) return false;
  job.payload = "";
  job.url = base + "/api/v1";
  if (op == "info") job.url += "/info";
  else if (op == "spool" || op == "filament") {
    if (!validUid(uid)) return false;
    job.url += "/" + op + "?tag=" + uid;
    if (op == "spool") job.url += "&allow_archived=true";
    job.url += "&limit=1";
  } else if (op == "preview" || op == "link") {
    if (!id.length() || id.length() > 10 || id[0] == '0') return false;
    for (unsigned i = 0; i < id.length(); ++i)
      if (!isdigit((unsigned char)id[i])) return false;
    job.url += "/spool/" + id;
    if (op == "link") {
      if (!validUid(uid) || !uid.equalsIgnoreCase(latest)) return false;
      job.url += "/tag";
      job.payload = "{\"uid\":\"" + uid + "\"}";
    }
  } else return false;
  return true;
}

static esp_err_t receive(esp_http_client_event_t *event) {
  if (event->event_id == HTTP_EVENT_ON_DATA && event->data_len > 0) {
    if (job.response.length() + event->data_len > 12288 ||
        !job.response.concat(static_cast<const char *>(event->data), event->data_len)) {
      job.oversized = true;
      return ESP_FAIL;
    }
  }
  return millis() - job.started > 16000 ? ESP_FAIL : ESP_OK;
}

static void fail(const char *reason) {
  job.status = 502;
  job.response = reason;
}

static void perform() {
  if (WiFi.status() != WL_CONNECTED) return fail("Reader Wi-Fi disconnected");
  bool tls = job.url.startsWith("https://");
  if (tls && time(nullptr) < 1704067200) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    for (int i = 0; i < 60 && time(nullptr) < 1704067200; ++i)
      vTaskDelay(pdMS_TO_TICKS(100));
    if (time(nullptr) < 1704067200) return fail("Reader clock not synced. Check NTP and retry.");
  }
  esp_http_client_config_t cfg = {};
  cfg.url = job.url.c_str();
  cfg.cert_pem = tls ? smRoots : nullptr;
  cfg.timeout_ms = 6000;
  cfg.disable_auto_redirect = true;
  cfg.event_handler = receive;
  auto client = esp_http_client_init(&cfg);
  if (!client) return fail("Cannot initialise reader HTTP client");
  esp_http_client_set_header(client, "Accept", "application/json");
  if (job.payload.length()) {
    esp_http_client_set_method(client, HTTP_METHOD_POST);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, job.payload.c_str(), job.payload.length());
  }
  esp_err_t result = esp_http_client_perform(client);
  int status = esp_http_client_get_status_code(client);
  esp_http_client_cleanup(client);
  if (job.oversized) return fail("Spoolman response too large");
  if (result != ESP_OK || status < 100)
    return fail(tls ? "Reader HTTPS failed. Check DNS, certificate and connectivity."
                    : "Reader HTTP failed. Check DNS and connectivity.");
  if (status >= 300 && status < 400) return fail("Use the final server URL without redirects");
  job.status = status;
  if (status >= 400) job.response = "Spoolman HTTP " + String(status);
}

static void worker(void *) {
  job.started = millis();
  perform();
  busy.store(false);
  vTaskDelete(nullptr);
}

static void install(WebServer &web, String &latest, String &scanId) {
  const char *headers[] = {"X-Spoolman"};
  web.collectHeaders(headers, 1);
  web.on("/spoolman/request", HTTP_POST, [&web, &latest, &scanId]() {
    if (web.header("X-Spoolman") != "1") return web.send(403, "text/plain", "Reader UI required");
    if (busy.load()) return web.send(429, "text/plain", "Reader busy");
    if (web.arg("op") == "link" && web.arg("scan") != scanId)
      return web.send(412, "text/plain", "Scan changed. Review the latest tag.");
    if (!prepare(web.arg("base"), web.arg("op"), web.arg("uid"), web.arg("id"), latest))
      return web.send(400, "text/plain", "Check server address and latest scan");
    ticket = String(esp_random(), HEX) + String(esp_random(), HEX);
    job.response = "";
    job.oversized = false;
    busy.store(true);
    if (xTaskCreate(worker, "spoolman", 12288, nullptr, 1, nullptr) != pdPASS) {
      busy.store(false);
      ticket = "";
      return web.send(503, "text/plain", "Reader memory low");
    }
    web.send(202, "text/plain", ticket);
  });
  web.on("/spoolman/result", HTTP_GET, [&web]() {
    web.sendHeader("Cache-Control", "no-store");
    if (!ticket.length() || web.arg("ticket") != ticket)
      return web.send(404, "text/plain", "Request superseded");
    if (busy.load()) return web.send(202, "text/plain", "");
    web.sendHeader("X-Content-Type-Options", "nosniff");
    web.send(job.status == 202 ? 502 : job.status,
             job.status < 300 ? "application/json" : "text/plain", job.response);
  });
}
} // namespace Spoolman
