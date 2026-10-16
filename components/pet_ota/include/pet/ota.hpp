#pragma once
namespace pet {
// Call after network initialization. An empty token leaves the endpoint disabled.
bool ota_start();
// Confirm a pending OTA image only after application/UI startup has succeeded.
bool ota_confirm_running();
void ota_boot_failed();
}
