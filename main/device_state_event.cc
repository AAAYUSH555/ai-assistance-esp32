#include "device_state_event.h"

#include <algorithm>
#include <utility>

ESP_EVENT_DEFINE_BASE(XIAOZHI_STATE_EVENTS);

DeviceStateEventManager& DeviceStateEventManager::GetInstance() {
    static DeviceStateEventManager instance;
    return instance;
}

uint32_t DeviceStateEventManager::RegisterStateChangeCallback(StateChangeCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    const uint32_t id = next_callback_id_++;
    callbacks_.push_back({id, std::move(callback)});
    return id;
}

void DeviceStateEventManager::UnregisterStateChangeCallback(uint32_t callback_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    callbacks_.erase(
        std::remove_if(callbacks_.begin(), callbacks_.end(),
                       [callback_id](const CallbackEntry& entry) {
                           return entry.id == callback_id;
                       }),
        callbacks_.end());
}

void DeviceStateEventManager::PostStateChangeEvent(DeviceState previous_state, DeviceState current_state) {
    device_state_event_data_t event_data = {
        .previous_state = previous_state,
        .current_state = current_state
    };
    esp_event_post(XIAOZHI_STATE_EVENTS, XIAOZHI_STATE_CHANGED_EVENT, &event_data, sizeof(event_data), portMAX_DELAY);
}

std::vector<DeviceStateEventManager::StateChangeCallback> DeviceStateEventManager::GetCallbacks() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<StateChangeCallback> callbacks;
    callbacks.reserve(callbacks_.size());
    for (const auto& entry : callbacks_) {
        callbacks.push_back(entry.callback);
    }
    return callbacks;
}

DeviceStateEventManager::DeviceStateEventManager() {
    esp_err_t err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_ERROR_CHECK(err);
    }

    ESP_ERROR_CHECK(esp_event_handler_register(XIAOZHI_STATE_EVENTS, XIAOZHI_STATE_CHANGED_EVENT, 
        [](void* handler_args, esp_event_base_t base, int32_t id, void* event_data) {
            auto* data = static_cast<device_state_event_data_t*>(event_data);
            auto& manager = DeviceStateEventManager::GetInstance();
            for (const auto& callback : manager.GetCallbacks()) {
                callback(data->previous_state, data->current_state);
            }
        }, nullptr));
}

DeviceStateEventManager::~DeviceStateEventManager() {
    esp_event_handler_unregister(XIAOZHI_STATE_EVENTS, XIAOZHI_STATE_CHANGED_EVENT, nullptr);
}