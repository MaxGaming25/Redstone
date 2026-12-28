import javax.swing.*;
import java.awt.*;

public class LauncherFrame extends JFrame {
    private final SettingsPanel settingsPanel;

    public LauncherFrame() {
        setTitle("Neon Siege Launcher");
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setSize(780, 660);
        setLocationRelativeTo(null);

        GameConfig cfg = ConfigManager.load();

        JPanel root = new JPanel(new BorderLayout(10, 10));
        root.setBorder(BorderFactory.createEmptyBorder(10, 10, 10, 10));

        JLabel title = new JLabel("NEON SIEGE - Desktop FPS", SwingConstants.CENTER);
        title.setFont(new Font("SansSerif", Font.BOLD, 22));
        root.add(title, BorderLayout.NORTH);

        settingsPanel = new SettingsPanel(cfg);
        root.add(settingsPanel, BorderLayout.CENTER);

        JButton save = new JButton("Save Settings");
        JButton launch = new JButton("Launch Game");

        JPanel buttons = new JPanel(new FlowLayout(FlowLayout.RIGHT));
        buttons.add(save);
        buttons.add(launch);
        root.add(buttons, BorderLayout.SOUTH);

        setContentPane(root);

        save.addActionListener(e -> {
            GameConfig updated = settingsPanel.readConfig();
            ConfigManager.save(updated);
            JOptionPane.showMessageDialog(this, "Settings saved.");
        });

        launch.addActionListener(e -> {
            GameConfig updated = settingsPanel.readConfig();
            ConfigManager.save(updated);
            dispose();
            new Thread(() -> {
                FpsGame game = new FpsGame(updated);
                game.start();
            }, "game-thread").start();
        });
    }
}
