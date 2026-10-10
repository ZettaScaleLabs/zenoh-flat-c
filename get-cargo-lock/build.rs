use std::{env, path::PathBuf};

#[path = "src/config.rs"]
mod config;

fn main() {
    println!("cargo:rustc-check-cfg=cfg(get_cargo_lock_enabled)");

    let manifest_dir = PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap());
    let blocking_file = manifest_dir.join(config::BLOCKING_FILE);
    println!("cargo:rerun-if-changed={}", blocking_file.display());

    if blocking_file.is_file() {
        return;
    }

    let lock = manifest_dir
        .ancestors()
        .map(|directory| directory.join("Cargo.lock"))
        .find(|candidate| candidate.is_file())
        .unwrap_or_else(|| {
            panic!(
                "get-cargo-lock could not find Cargo.lock above its injected proxy at {}",
                manifest_dir.display()
            )
        });

    println!("cargo:rerun-if-changed={}", lock.display());
    println!("cargo:rustc-cfg=get_cargo_lock_enabled");
    println!("cargo:rustc-env=GET_CARGO_LOCK_PATH={}", lock.display());
}
