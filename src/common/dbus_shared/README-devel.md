This directory defines our interprocess API.  Our interprocess communication is built on top of D-Bus.

We define two separate interfaces:

One is the `MPRIS` interface, which is a standardized API designed for multimedia applications. Any other process on the system that understands MPRIS can communicate with us (e.g. if your keyboard has multimedia buttons, they likely are configured to connect with an MPRIS app.)

The other is a custom interface which gives greater control, but requires specific knowledge about how our backend works.

## XML Files

These two interfaces are defined in two XML files: `mpris.xml` and `mcotp.xml`. These can be edited to change the APIs.

## Generated code

The build process uses the XML files to generate C code, which lives in the `generated` directory. These files should never be modified by hand, because the next build will overwrite any changes you make to them.

The generated C code is a bit frustrating, because it only does about 2/3 of the work you'd expect/desire. For example, (de)serialization of data to/from these C functions is complicated and fiddly. If you make mistakes here, it's unlikely the compiler will be able to detect them, and you will just have to debug the built program instead. Online documentation on D-Bus is practically non-existant, especially for the code generator.

## Frontend?

You might be asking "If this is a **server**, then why is the code in the **frontend** directory?"

Well, from the point of view of a music playing app, the `dbus_server` is the interface that talks to users (or other apps). So, from the point of view of this code, it is indeed a "frontend".
