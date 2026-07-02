import re

with open("src/ui/MapGraphicsView.cpp", "r") as f:
    content = f.read()

def get_replacement(obj_name, color):
    return f"""
    if (!{obj_name}.trajectory.empty()) {{
      QPainterPath path;
      QPointF startPt = mapToRadar(currentMapName, {obj_name}.trajectory[0].first, {obj_name}.trajectory[0].second);
      path.moveTo(startPt);
      for (size_t i = 1; i < {obj_name}.trajectory.size(); ++i) {{
          QPointF pt = mapToRadar(currentMapName, {obj_name}.trajectory[i].first, {obj_name}.trajectory[i].second);
          path.lineTo(pt);
      }}
      auto *pathItem = new QGraphicsPathItem(path);
      QPen trajPen(QColor({color}));
      trajPen.setCosmetic(true);
      trajPen.setWidth(2);
      trajPen.setStyle(Qt::DashLine);
      pathItem->setPen(trajPen);
      pathItem->setZValue(14);
      scene->addItem(pathItem);
      m_trajectoryItems.append(pathItem);
    }}
"""

# Smoke
content = re.sub(
    r"    // Trajectory line: throw pos → landing pos.*?m_trajectoryItems\.append\(line\);\n    \}",
    get_replacement("smoke", "255, 255, 255, 100").strip('\n'),
    content, flags=re.DOTALL
)

# Fire
content = re.sub(
    r"    // Trajectory line: throw pos → landing pos.*?m_trajectoryItems\.append\(line\);\n    \}",
    get_replacement("fire", "255, 80, 40, 100").strip('\n'),
    content, flags=re.DOTALL
)

# Nade
content = re.sub(
    r"    QPointF throwPos = mapToRadar\(currentMapName, nade\.throwX, nade\.throwY\);.*?m_trajectoryItems\.append\(line\);\n    \}",
    get_replacement("nade", "255, 255, 0, penAlpha").strip('\n'),
    content, flags=re.DOTALL
)

# Flash
content = re.sub(
    r"    QPointF throwPos = mapToRadar\(currentMapName, flash\.throwX, flash\.throwY\);.*?m_trajectoryItems\.append\(line\);\n    \}",
    get_replacement("flash", "200, 220, 255, penAlpha").strip('\n'),
    content, flags=re.DOTALL
)

with open("src/ui/MapGraphicsView.cpp", "w") as f:
    f.write(content)
