#pragma once

#include "utils.h"

#include <memory>
#include <atomic>
#include <string>
#include <map>
#include <vector>
#include <ostream>

/**
 * This file provides a C++ bridge to the low-level dbus C functions that we're using.
 *
 * The two classes of most interest are:
 *   - DBGateway, which defines dbus services
 *   - DBSession, which represents a connection to dbus
 */

class IPCControllerImpl;

// Callback function to be called when dbus calls/reads/writes
using DBMethodCallback = void (*)(IPCControllerImpl*);
using DBPropertyReadCallback = void* (*)(IPCControllerImpl*);


/*
 * This connects dbus method requests to callback functions.
 *
 * Note that methods can DECLARE input argument types, but as of now, arguments will not actually be available to callbacks (because we don't yet need this)
 * Argument types are specified as strings, using the same scheme as dbus itself ("b" means booleam, "q" means uint16, etc.)
 */
struct DBMethodData {
    UnicodeString name;
    DBMethodCallback callback;
    std::vector<UnicodeString> argTypes;
    DBMethodData(const UnicodeString& name, DBMethodCallback callback, const std::vector<UnicodeString>& argTypes = {}): name(name), callback(callback), argTypes(argTypes) {}
    void write(std::ostream& os, int indent) const {
        os << std::string(indent, ' ') << "<method name=\"" << name.to_utf8_string() << "\">\n";
        for (auto argType: argTypes) {
            os << std::string(indent + 2, ' ') << "<arg type=\"" << argType.to_utf8_string() << "\" direction=\"in\" />";
        }
        os << std::string(indent, ' ') << "</method>\n";
    }
};


/**
 * This connects dbus property read requests to callback function.
 *
 * Note that we currently support readonly properties ONLY.
 */
struct DBPropertyData {
    UnicodeString name;
    DBPropertyReadCallback callback;
    UnicodeString type;
    bool isWritable;
    DBPropertyData(const UnicodeString& name, DBPropertyReadCallback callback, const UnicodeString& type, bool isWritable = false):
        name(name), callback(callback), type(type), isWritable(isWritable) {}
    void write(std::ostream& os, int indent) const {
        auto access = isWritable ? "readwrite" : "read";
        os << std::string(indent, ' ') << "<property name=\"" << name.to_utf8_string() << "\" type=\"" << type.to_utf8_string() << "\" access=\"" << access << "\" />\n";
    }
};

/*
 * An interface is just a named collection of methods and properties
 */
struct DBInterface {
    UnicodeString name;
    std::vector<DBPropertyData> properties;
    std::map<UnicodeString, std::size_t> propertyNameToIndex;
    std::vector<DBMethodData> methods;
    std::map<UnicodeString, std::size_t> methodNameToIndex;
    DBInterface(const UnicodeString& name, const std::vector<DBPropertyData>& properties, const std::vector<DBMethodData>& methods):
        name(name), properties(properties), methods(methods)
    {
        std::size_t index = 0;
        for (auto p: properties) {
            propertyNameToIndex[p.name] = index;
            ++index;
        }

        index = 0;
        for (auto m: methods) {
            methodNameToIndex[m.name] = index;
            ++index;
        }
    }

    DBPropertyData get_property_with_name(const UnicodeString& propertyName) {
        auto index = propertyNameToIndex[propertyName];
        return properties[index];
    }

    DBMethodData get_method_with_name(const UnicodeString& methodName) {
        auto index = methodNameToIndex[methodName];
        return methods[index];
    }

    void write(std::ostream& os, int indent) const {
        os << std::string(indent, ' ') << "<interface name='" << name.to_utf8_string() << "'>\n";
        for (auto p: properties) {
            p.write(os, indent + 2);
        }
        for (auto m: methods) {
            m.write(os, indent + 2);
        }
        os << std::string(indent, ' ') << "</interface>\n";
    }
};

/*
 * An object is a thing that implements one or more interfaces and is identified by a path
 */
struct DBObject {
    UnicodeString path;
    std::vector<DBInterface> interfaces;
    DBObject(const UnicodeString& path, const std::vector<DBInterface>& interfaces): path(path), interfaces(interfaces) {}
    void write(std::ostream& os, int indent=0) const {
        os << std::string(indent, ' ') << "<node>\n";
        for (auto i: interfaces) {
            i.write(os, indent + 2);
        }
        os << std::string(indent, ' ') << "</node>\n";
    }
};

/*
 * This represents a single "bus name", which contains a single object.
 * A bus name is used by other applications to find this application on the dbus.
 *
 * Note that it seems like dbus will actually allow access to ALL objects via all bus names, regardless of which name
 * owns which objects.
 */
struct DBBus {
    UnicodeString name;
    DBObject object;
    DBBus(const UnicodeString& name, const DBObject& object): name(name), object(object) {}
};

/**
 * This class is used to define the services that we are exposing to dbus. Generally:
 *   - A Gateway defines one or more "bus names"
 *   - Each bus name defines a dbus "object"  (TODO: objects are echoed across all bus names!)
 *   - Each object defines one or more dbus "interfaces"
 *   - Each interface defines one or more "methods"
 *   - Each method defines a callback function
 */
struct DBGateway {
    std::map<UnicodeString, DBBus> nameToBus;
    std::map<UnicodeString, DBBus> objectPathToBus;
    IPCControllerImpl* impl;

    std::vector<UnicodeString> get_bus_names() {
        std::vector<UnicodeString> names;
        for (auto item: nameToBus) {
            names.push_back(item.first);
        }
        return names;
    }
    DBBus get_bus_data(const UnicodeString& busName) {
        return nameToBus.at(busName);
    }
    DBBus get_bus_data_for_object(const UnicodeString& objectPath) {
        return objectPathToBus.at(objectPath);
    }
    DBGateway(IPCControllerImpl* impl, const std::vector<DBBus> buses): impl(impl) {
        for (auto bus: buses) {
            nameToBus.insert(std::make_pair(bus.name, bus));
            objectPathToBus.insert(std::make_pair(bus.object.path, bus));
        }
    }
};

// Utility function to generate our entire dbus configuration
DBGateway get_standard_dbus_config(IPCControllerImpl* impl);


/**
 * This class represents our connection to dbus.
 */
class DBSession {
    private:
        DBGateway gateway;

        // TODO: this must be expanded!
        std::atomic<void*> loopData{nullptr};

    public:
        DBSession(const DBGateway& gateway): gateway(gateway) {}

        // This is a long-running main loop
        void run();

        // This function can be called from any thread, and will cause the main loop to exit (if it is running)
        void request_stop();
};
