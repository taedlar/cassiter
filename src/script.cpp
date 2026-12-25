#include "vm_executor.hpp"
#include "vm_sandbox.hpp"

std::string script(const std::string& method, int key) {
    static auto vm = std::make_shared<lpcvm::Sandbox>("mudlib");
    static auto world = vm->load_object("harbor.lpc").lock().value();
    lpcvm::DataStack data;
    lpcvm::ReturnStack frames;
    auto id = vm->make_shared_string(method);
    data.push(int32_t(key));
    if (world->call_method(&*id, &data, &frames, 1) != 1)
        throw std::runtime_error("LPC call failed: " + method);
    return std::string(data.top_string());
}
