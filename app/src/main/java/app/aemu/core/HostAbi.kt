package app.aemu.core

import android.os.Process
import java.io.File

/**
 * Host/guest ABI gate. A 32-bit Android process cannot load or execute the existing
 * AArch64 engine artifacts. Keep this check separate from GuestImage.abi: guest ABI
 * never determines the bitness of the Android app process.
 */
internal object HostAbi {
    val is64BitProcess: Boolean by lazy { Process.is64Bit() }

    fun missingLegacyHostArtifacts(paths: VmPaths, engine: Engine, directArm32: Boolean): List<String> {
        if (is64BitProcess) return emptyList()
        val required = buildList {
            if (!directArm32) add(engine.qemu)
            add(engine.binderd)
            add(engine.glserverd)
            add(engine.runner)
        }
        return required.filter { it.isNotBlank() }.distinct()
            .filter { !paths.nativeBin(it).let { file -> file.isFile && file.canExecute() } }
    }

    fun requireSupported(paths: VmPaths, engine: Engine, guestAbi: String, directArm32: Boolean = false) {
        if (is64BitProcess) return
        require(engine != Engine.N64 && guestAbi != "arm64-v8a") {
            "This 64-bit guest requires an ARM64 host process; ARM32 host execution is not implemented."
        }
        val missing = missingLegacyHostArtifacts(paths, engine, directArm32)
        require(missing.isEmpty()) {
            "ARM32 host runtime is incomplete. Missing executable(s): ${missing.joinToString()}. " +
                "The ARM32 bootstrap helpers alone are not a complete emulator engine."
        }
    }
}
