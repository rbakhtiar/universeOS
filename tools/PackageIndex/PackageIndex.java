
import java.nio.file.*;
import java.util.*;

public class PackageIndex {

    public static void main(String[] args) throws Exception {

        Path path = Path.of(
            args.length > 0
                ? args[0]
                : "packages/index.psv"
        );

        if (!Files.exists(path)) {
            System.err.println("Package index missing.");
            System.exit(1);
        }

        List<String> entries = Files.readAllLines(path);

        System.out.println("UNIVERSEOS PACKAGE INDEX");
        System.out.println("------------------------");

        int count = 0;

        for (String line : entries) {
            if (line.isBlank()) continue;

            String[] fields = line.split("\\|", -1);

            if (fields.length != 4) {
                throw new IllegalArgumentException(
                    "Invalid package entry: " + line
                );
            }

            for (String field : fields) {
                if (field.isBlank()) {
                    throw new IllegalArgumentException(
                        "Empty package field."
                    );
                }
            }

            System.out.printf(
                "%-30s %-18s %-10s [%s]%n",
                fields[0],
                fields[1],
                fields[2],
                fields[3]
            );

            count++;
        }

        System.out.println("------------------------");
        System.out.println("Packages indexed: " + count);
    }
}
