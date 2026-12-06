#ifndef _DEVICE_STATE_EVENT_H_
#define _DEVICE_STATE_EVENT_H_

#include <esp_event.h>
#include <cstdint>
#include <functional>
#include <vector>
#include <mutex>
#include "device_state.h"

ESP_EVENT_DECLARE_BASE(XIAOZHI_STATE_EVENTS);

enum {
    XIAOZHI_STATE_CHANGED_EVENT,
};

struct device_state_event_data_t {
    DeviceState previous_state;
    DeviceState current_state;
};

class DeviceStateEventManager {
public:
    static DeviceStateEventManager& GetInstance();
    DeviceStateEventManager(const DeviceStateEventManager&) = delete;
    DeviceStateEventManager& operator=(const DeviceStateEventManager&) = delete;

    using StateChangeCallback = std::function<void(DeviceState, DeviceState)>;

    // Returns an ID that can be passed to UnregisterStateChangeCallback().
    uint32_t RegisterStateChangeCallback(StateChangeCallback callback);
    void UnregisterStateChangeCallback(uint32_t callback_id);
    void PostStateChangeEvent(DeviceState previous_state, DeviceState current_state);
    std::vector<StateChangeCallback> GetCallbacks();

private:
    DeviceStateEventManager();
    ~DeviceStateEventManager();

    struct CallbackEntry {
        uint32_t id;
        StateChangeCallback callback;
    };

    std::vector<CallbackEntry> callbacks_;
    uint32_t next_callback_id_ = 1;
    std::mutex mutex_;
};

#endif // _DEVICE_STATE_EVENT_H_ 