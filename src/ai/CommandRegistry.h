#pragma once
#include <map>
#include <memory>
#include "ai/ICommand.h"

// Closed list of actions: anything not registered is rejected.
class CommandRegistry {
public:
    void add(std::unique_ptr<ICommand> command) {
        const std::string name = command->intent();
        commands_[name] = std::move(command);
    }

    CommandResult dispatch(CommandContext& context, const Intent& intent) {
        const auto it = commands_.find(intent.name);
        if (it == commands_.end()) return {false, "No puedo ejecutar esa orden: " + intent.clause};
        return it->second->execute(context, intent);
    }

private:
    std::map<std::string, std::unique_ptr<ICommand>> commands_;
};
