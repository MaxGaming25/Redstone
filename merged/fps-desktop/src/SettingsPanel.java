import javax.swing.*;
import java.awt.*;

public class SettingsPanel extends JPanel {
    private final JComboBox<String> resolutionBox = new JComboBox<>(GameConfig.RESOLUTIONS);
    private final JComboBox<String> displayModeBox = new JComboBox<>(new String[]{"Windowed", "Borderless", "Fullscreen"});
    private final JCheckBox vSyncBox = new JCheckBox("Enable V-Sync");
    private final JComboBox<String> fpsCapBox = new JComboBox<>(new String[]{"Uncapped", "60", "90", "120", "144", "240"});

    private final JComboBox<String> overallPresetBox = new JComboBox<>(new String[]{"Low", "Medium", "High", "Ultra", "Epic", "Custom"});
    private final JComboBox<String> textureQualityBox = new JComboBox<>(new String[]{"Low", "Medium", "High", "Ultra", "Epic"});
    private final JComboBox<String> shadowQualityBox = new JComboBox<>(new String[]{"Low", "Medium", "High", "Ultra", "Epic"});
    private final JComboBox<String> aaBox = new JComboBox<>(new String[]{"None", "FXAA", "MSAA", "TAA"});
    private final JComboBox<String> anisoBox = new JComboBox<>(new String[]{"Off", "2x", "4x", "8x", "16x"});
    private final JComboBox<String> effectsBox = new JComboBox<>(new String[]{"Low", "Medium", "High", "Ultra", "Epic"});

    private final JCheckBox rayTracingBox = new JCheckBox("Ray Tracing (simulated)");
    private final JCheckBox aoBox = new JCheckBox("Ambient Occlusion");
    private final JCheckBox giBox = new JCheckBox("Global Illumination (simulated)");
    private final JCheckBox volumetricBox = new JCheckBox("Volumetric Lighting");
    private final JComboBox<String> tessellationBox = new JComboBox<>(new String[]{"Off", "Low", "Medium", "High"});
    private final JComboBox<String> particlesBox = new JComboBox<>(new String[]{"Low", "Medium", "High", "Ultra", "Epic"});

    private final JSlider drawDistanceSlider = new JSlider(50, 200, 100);
    private final JSlider textureBudgetSlider = new JSlider(512, 8192, 2048);
    private final JComboBox<String> dynamicResBox = new JComboBox<>(new String[]{"Off", "Auto", "FSR-like"});
    private final JSlider shadowDistanceSlider = new JSlider(50, 200, 100);
    private final JSlider lodSlider = new JSlider(50, 200, 100);

    private final JCheckBox hdrBox = new JCheckBox("HDR (simulated)");
    private final JSlider brightnessSlider = new JSlider(-50, 50, 0);
    private final JSlider contrastSlider = new JSlider(50, 150, 100);
    private final JSlider saturationSlider = new JSlider(50, 150, 100);
    private final JSlider fovSlider = new JSlider(60, 110, 75);
    private final JCheckBox motionBlurBox = new JCheckBox("Motion Blur");
    private final JComboBox<String> refreshSyncBox = new JComboBox<>(new String[]{"Default", "Adaptive", "Fast"});

    public SettingsPanel(GameConfig cfg) {
        setLayout(new BorderLayout(8, 8));
        setBorder(BorderFactory.createEmptyBorder(8, 8, 8, 8));

        JTabbedPane tabs = new JTabbedPane();
        tabs.addTab("Basic", makeBasicPanel());
        tabs.addTab("Quality", makeQualityPanel());
        tabs.addTab("Advanced", makeAdvancedPanel());
        tabs.addTab("Performance", makePerformancePanel());
        tabs.addTab("Additional", makeAdditionalPanel());

        add(tabs, BorderLayout.CENTER);

        overallPresetBox.addActionListener(e -> {
            String p = (String) overallPresetBox.getSelectedItem();
            if (p != null && !"Custom".equals(p)) {
                GameConfig temp = readConfig();
                temp.overallPreset = p;
                temp.applyOverallPreset();
                loadConfigIntoControls(temp, false);
            }
        });

        loadConfigIntoControls(cfg, true);
    }

    public void loadConfigIntoControls(GameConfig cfg, boolean includePreset) {
        resolutionBox.setSelectedItem(GameConfig.getResolutionLabel(cfg.width, cfg.height));
        displayModeBox.setSelectedItem(cfg.displayMode);
        vSyncBox.setSelected(cfg.vSync);
        fpsCapBox.setSelectedItem(cfg.fpsCap <= 0 ? "Uncapped" : Integer.toString(cfg.fpsCap));

        if (includePreset) overallPresetBox.setSelectedItem(cfg.overallPreset);
        textureQualityBox.setSelectedItem(cfg.textureQuality);
        shadowQualityBox.setSelectedItem(cfg.shadowQuality);
        aaBox.setSelectedItem(cfg.antiAliasing);
        anisoBox.setSelectedItem(cfg.anisotropicFiltering);
        effectsBox.setSelectedItem(cfg.effectsQuality);

        rayTracingBox.setSelected(cfg.rayTracing);
        aoBox.setSelected(cfg.ambientOcclusion);
        giBox.setSelected(cfg.globalIllumination);
        volumetricBox.setSelected(cfg.volumetricLighting);
        tessellationBox.setSelectedItem(cfg.tessellation);
        particlesBox.setSelectedItem(cfg.particleEffects);

        drawDistanceSlider.setValue(cfg.drawDistance);
        textureBudgetSlider.setValue(cfg.textureStreamingBudget);
        dynamicResBox.setSelectedItem(cfg.dynamicResolution);
        shadowDistanceSlider.setValue(cfg.shadowDistance);
        lodSlider.setValue(cfg.lod);

        hdrBox.setSelected(cfg.hdr);
        brightnessSlider.setValue(cfg.brightness);
        contrastSlider.setValue(cfg.contrast);
        saturationSlider.setValue(cfg.saturation);
        fovSlider.setValue(cfg.fov);
        motionBlurBox.setSelected(cfg.motionBlur);
        refreshSyncBox.setSelectedItem(cfg.refreshSync);
    }

    public GameConfig readConfig() {
        GameConfig cfg = new GameConfig();

        int[] res = GameConfig.parseResolution((String) resolutionBox.getSelectedItem());
        cfg.width = res[0];
        cfg.height = res[1];
        cfg.displayMode = (String) displayModeBox.getSelectedItem();
        cfg.vSync = vSyncBox.isSelected();
        cfg.fpsCap = "Uncapped".equals(fpsCapBox.getSelectedItem()) ? 0 : Integer.parseInt((String) fpsCapBox.getSelectedItem());

        cfg.overallPreset = (String) overallPresetBox.getSelectedItem();
        cfg.textureQuality = (String) textureQualityBox.getSelectedItem();
        cfg.shadowQuality = (String) shadowQualityBox.getSelectedItem();
        cfg.antiAliasing = (String) aaBox.getSelectedItem();
        cfg.anisotropicFiltering = (String) anisoBox.getSelectedItem();
        cfg.effectsQuality = (String) effectsBox.getSelectedItem();

        cfg.rayTracing = rayTracingBox.isSelected();
        cfg.ambientOcclusion = aoBox.isSelected();
        cfg.globalIllumination = giBox.isSelected();
        cfg.volumetricLighting = volumetricBox.isSelected();
        cfg.tessellation = (String) tessellationBox.getSelectedItem();
        cfg.particleEffects = (String) particlesBox.getSelectedItem();

        cfg.drawDistance = drawDistanceSlider.getValue();
        cfg.textureStreamingBudget = textureBudgetSlider.getValue();
        cfg.dynamicResolution = (String) dynamicResBox.getSelectedItem();
        cfg.shadowDistance = shadowDistanceSlider.getValue();
        cfg.lod = lodSlider.getValue();

        cfg.hdr = hdrBox.isSelected();
        cfg.brightness = brightnessSlider.getValue();
        cfg.contrast = contrastSlider.getValue();
        cfg.saturation = saturationSlider.getValue();
        cfg.fov = fovSlider.getValue();
        cfg.motionBlur = motionBlurBox.isSelected();
        cfg.refreshSync = (String) refreshSyncBox.getSelectedItem();

        if ("Custom".equals(cfg.overallPreset)) {
            return cfg;
        }

        return cfg;
    }

    private JPanel makeBasicPanel() {
        JPanel p = new JPanel(new GridBagLayout());
        GridBagConstraints gc = defaults();

        addRow(p, gc, "Resolution", resolutionBox);
        addRow(p, gc, "Display Mode", displayModeBox);
        addRow(p, gc, "Frame Limit", fpsCapBox);
        addRow(p, gc, "V-Sync", vSyncBox);

        return p;
    }

    private JPanel makeQualityPanel() {
        JPanel p = new JPanel(new GridBagLayout());
        GridBagConstraints gc = defaults();

        addRow(p, gc, "Overall Preset", overallPresetBox);
        addRow(p, gc, "Texture Quality", textureQualityBox);
        addRow(p, gc, "Shadow Quality", shadowQualityBox);
        addRow(p, gc, "Anti-Aliasing", aaBox);
        addRow(p, gc, "Anisotropic", anisoBox);
        addRow(p, gc, "Post-Processing", effectsBox);

        return p;
    }

    private JPanel makeAdvancedPanel() {
        JPanel p = new JPanel(new GridBagLayout());
        GridBagConstraints gc = defaults();

        addRow(p, gc, "Ray Tracing", rayTracingBox);
        addRow(p, gc, "Ambient Occlusion", aoBox);
        addRow(p, gc, "Global Illumination", giBox);
        addRow(p, gc, "Volumetric Light", volumetricBox);
        addRow(p, gc, "Tessellation", tessellationBox);
        addRow(p, gc, "Particle Effects", particlesBox);

        return p;
    }

    private JPanel makePerformancePanel() {
        JPanel p = new JPanel(new GridBagLayout());
        GridBagConstraints gc = defaults();

        addRow(p, gc, "Draw Distance", drawDistanceSlider);
        addRow(p, gc, "Texture Budget (MB)", textureBudgetSlider);
        addRow(p, gc, "Dynamic Resolution", dynamicResBox);
        addRow(p, gc, "Shadow Distance", shadowDistanceSlider);
        addRow(p, gc, "LOD", lodSlider);

        return p;
    }

    private JPanel makeAdditionalPanel() {
        JPanel p = new JPanel(new GridBagLayout());
        GridBagConstraints gc = defaults();

        addRow(p, gc, "HDR", hdrBox);
        addRow(p, gc, "Brightness", brightnessSlider);
        addRow(p, gc, "Contrast", contrastSlider);
        addRow(p, gc, "Saturation", saturationSlider);
        addRow(p, gc, "Field of View", fovSlider);
        addRow(p, gc, "Motion Blur", motionBlurBox);
        addRow(p, gc, "Refresh Sync", refreshSyncBox);

        return p;
    }

    private GridBagConstraints defaults() {
        GridBagConstraints gc = new GridBagConstraints();
        gc.insets = new Insets(6, 6, 6, 6);
        gc.fill = GridBagConstraints.HORIZONTAL;
        gc.weightx = 1;
        gc.gridx = 0;
        gc.gridy = 0;
        return gc;
    }

    private void addRow(JPanel p, GridBagConstraints gc, String label, Component c) {
        JLabel l = new JLabel(label + ":");
        gc.gridx = 0;
        gc.weightx = 0.35;
        p.add(l, gc);

        gc.gridx = 1;
        gc.weightx = 0.65;
        p.add(c, gc);
        gc.gridy++;
    }
}
