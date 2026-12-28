import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.HashMap;
import java.util.Map;
import java.util.Properties;

public class ConfigManager {
    private static final Path CONFIG_PATH = Path.of("settings.properties");

    public static GameConfig load() {
        if (!Files.exists(CONFIG_PATH)) {
            return new GameConfig();
        }

        Properties props = new Properties();
        try (InputStream in = Files.newInputStream(CONFIG_PATH)) {
            props.load(in);
        } catch (IOException e) {
            return new GameConfig();
        }

        Map<String, String> map = new HashMap<>();
        for (String name : props.stringPropertyNames()) {
            map.put(name, props.getProperty(name));
        }
        return GameConfig.fromMap(map);
    }

    public static void save(GameConfig cfg) {
        Properties props = new Properties();
        for (Map.Entry<String, String> entry : cfg.toMap().entrySet()) {
            props.setProperty(entry.getKey(), entry.getValue());
        }

        try (OutputStream out = Files.newOutputStream(CONFIG_PATH)) {
            props.store(out, "Neon Siege desktop settings");
        } catch (IOException ignored) {
        }
    }
}
