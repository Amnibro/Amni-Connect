import java.util.Properties
plugins {
    id("com.android.application")
}
val ksFile = listOfNotNull(
    System.getenv("AMNI_CONNECT_SIGNING"),
    "${System.getProperty("user.home")}/.config/amni/signing/android/amni-connect.properties"
).map(::File).firstOrNull { it.exists() }
val ksProp = Properties().apply { ksFile?.inputStream()?.use { load(it) } }
android {
    namespace = "com.amni.connect"
    compileSdk = 36
    defaultConfig {
        applicationId = "com.amni.connect"
        minSdk = 26
        targetSdk = 36
        versionCode = 170
        versionName = "1.7.0"
        ndk { abiFilters += listOf("arm64-v8a", "x86_64") }
    }
    signingConfigs {
        create("release") {
            storeFile = ksProp.getProperty("storeFile")?.let { file(it) }
            storePassword = ksProp.getProperty("storePassword", "")
            keyAlias = ksProp.getProperty("keyAlias", "")
            keyPassword = ksProp.getProperty("keyPassword", "")
        }
    }
    buildTypes {
        release {
            isMinifyEnabled = false
            isDebuggable = false
            signingConfig = if (ksFile != null) signingConfigs.getByName("release") else signingConfigs.getByName("debug")
        }
        debug { isDebuggable = true }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    testOptions {
        unitTests.isReturnDefaultValues = true
        unitTests.all { it.systemProperty("java.library.path", "${rootDir}/../../helium/build-host") }
    }
}
dependencies {
    implementation("com.google.zxing:core:3.5.3")
    testImplementation("junit:junit:4.13.2")
}
