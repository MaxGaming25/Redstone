import javax.swing.*;
import java.awt.*;

public class InGameSettingsDialog extends JDialog {
    private final SettingsPanel settingsPanel;
    private GameConfig updatedConfig;
    private boolean applyAndResume;
    private boolean returnToLauncher;

    public InGameSettingsDialog(JFrame owner, GameConfig currentConfig) {
        super(owner, "In-Game Graphics Settings", true);
        setDefaultCloseOperation(DISPOSE_ON_CLOSE);
        setSize(760, 640);
        setLocationRelativeTo(owner);

        settingsPanel = new SettingsPanel(currentConfig.copy());

        JLabel note = new JLabel("Resolution and display mode are saved now and take full effect on next launch.");

        JButton saveResume = new JButton("Apply & Resume");
        JButton resume = new JButton("Resume");
        JButton backToLauncher = new JButton("Back To Launcher");

        JPanel buttons = new JPanel(new FlowLayout(FlowLayout.RIGHT));
        buttons.add(backToLauncher);
        buttons.add(resume);
        buttons.add(saveResume);

        setLayout(new BorderLayout(8, 8));
        add(settingsPanel, BorderLayout.CENTER);
        add(note, BorderLayout.NORTH);
        add(buttons, BorderLayout.SOUTH);

        saveResume.addActionListener(e -> {
            updatedConfig = settingsPanel.readConfig();
            ConfigManager.save(updatedConfig);
            applyAndResume = true;
            dispose();
        });

        resume.addActionListener(e -> {
            applyAndResume = false;
            dispose();
        });

        backToLauncher.addActionListener(e -> {
            updatedConfig = settingsPanel.readConfig();
            ConfigManager.save(updatedConfig);
            returnToLauncher = true;
            dispose();
        });
    }

    public boolean shouldApplyAndResume() {
        return applyAndResume;
    }

    public boolean shouldReturnToLauncher() {
        return returnToLauncher;
    }

    public GameConfig getUpdatedConfig() {
        return updatedConfig;
    }
}
