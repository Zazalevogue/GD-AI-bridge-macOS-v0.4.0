# Protocole d'extension GD AI Bridge (v1)

Facultatif : sans lui, l'IA peut déjà lire les réglages d'un mod et presser ses boutons.

Dans le `mod.json` du mod :

```json
"data": { "gd-ai-bridge": { "protocol": 1, "capabilities": [ { "id": "paint", "description": "..." } ] } }
```

Dans son code (aucune dépendance au bridge) :

```cpp
#include <Geode/loader/Dispatch.hpp>

$execute {
    geode::Dispatch<std::string_view, matjson::Value const&, matjson::Value&>(
        std::string("ribomdev.gd-ai-bridge/call/") + GEODE_MOD_ID
    ).listen([](std::string_view capability, matjson::Value const& input, matjson::Value& result) {
        if (capability != "paint") return false;
        result = true;
        return true;
    }).leak();
}
```
