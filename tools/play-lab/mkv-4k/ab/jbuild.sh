set -eu
javac --release 17 -proc:none -nowarn -cp "before/product:$(cat jvm/basecp)" -d jvm/test jvm/*.java
