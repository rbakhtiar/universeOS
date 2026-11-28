import java.util.LinkedHashMap;
import java.util.Map;

public class Packages {

    private static final Map<String, String> packages =
        new LinkedHashMap<>();

    public static void main(String[] args) {

        packages.put("files", "File Manager");
        packages.put("terminal", "Universe Terminal");
        packages.put("settings", "System Settings");
        packages.put("monitor", "System Monitor");

        System.out.println("universeOS Package Catalog");
        System.out.println("--------------------------");

        for (Map.Entry<String, String> entry :
                packages.entrySet()) {

            System.out.println(
                entry.getKey() + " - " + entry.getValue()
            );
        }

        System.out.println("\nTotal packages: " + packages.size());
    }
}
