"""畫出 exports/preview.png（左：剖面與零件，右：外觀與介面件）。需要 cadquery 附的 vtk。"""

import vtk

import capsule as c
import params as p

ORANGE, GREEN, BLUE, GOLD, GREY = (0.93, 0.55, 0.2), (0.1, 0.45, 0.25), (0.35, 0.55, 0.85), (0.85, 0.75, 0.55), (0.75, 0.75, 0.78)


def color(n):
    if n in ("shell", "cap") or n.startswith("if_"):
        return ORANGE
    if n.startswith("rail") or n.endswith("bulkhead"):
        return (0.98, 0.8, 0.45)
    if n.endswith("pcb"):
        return GREEN
    if "battery" in n:
        return BLUE
    if n == "gps":
        return GOLD
    if "standoff" in n or "nut" in n:
        return GREY
    return (0.2, 0.3, 0.6)


def add(r, solid, rgb):
    pts, cells = vtk.vtkPoints(), vtk.vtkCellArray()
    base = 0
    for s in solid.solids().vals():
        v, t = s.tessellate(0.1)
        for q in v:
            pts.InsertNextPoint(q.x, q.y, q.z)
        for q in t:
            cells.InsertNextCell(3)
            for k in q:
                cells.InsertCellPoint(base + k)
        base += len(v)
    d = vtk.vtkPolyData()
    d.SetPoints(pts)
    d.SetPolys(cells)
    m = vtk.vtkPolyDataMapper()
    m.SetInputData(d)
    a = vtk.vtkActor()
    a.SetMapper(m)
    a.GetProperty().SetColor(*rgb)
    a.GetProperty().SetInterpolationToFlat()
    r.AddActor(a)


def main():
    parts, comps, extra = c.build(), c.components(), c.interfaces()
    half = c.box(0, 40, -40, 40, -40, 300)
    w = vtk.vtkRenderWindow()
    w.SetOffScreenRendering(1)
    w.SetSize(1500, 1100)
    w.SetMultiSamples(4)
    views = [vtk.vtkRenderer() for _ in range(2)]
    for i, r in enumerate(views):
        r.SetViewport(i / 2, 0, (i + 1) / 2, 1)
        r.SetBackground(1, 1, 1)
        w.AddRenderer(r)
    for n, s in {**parts, **comps}.items():
        shown = s.cut(half) if n in ("shell", "cap", "rail_right") else s
        if shown.solids().size():
            add(views[0], shown, color(n))
    down = c.p.SHOULDER_T
    chop = extra["if_chopstick"].rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, -down - 6))
    stick = c.cq.Workplane("YZ").circle(p.CHOP_D / 2).extrude(70).translate((-35, 0, -down - 6 - p.IF_PLATE - 2 - p.CHOP_D / 2))
    add(views[1], parts["shell"], ORANGE)
    add(views[1], parts["cap"], ORANGE)
    add(views[1], chop, (0.55, 0.75, 0.45))
    add(views[1], stick, GOLD)
    male = extra["if_stack_male"].translate((0, 0, c.END_Z + 6))
    female = extra["if_stack_female"].rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, c.END_Z + 6 + 30))
    add(views[1], male, (0.55, 0.75, 0.45))
    add(views[1], female, (0.45, 0.6, 0.8))
    for r, pos in zip(views, ((200, -150, 200), (200, -190, 210))):
        cam = r.GetActiveCamera()
        cam.SetFocalPoint(0, 0, 98)
        cam.SetPosition(*pos)
        cam.SetViewUp(0, 0, 1)
        cam.ParallelProjectionOn()
        cam.SetParallelScale(130)
        r.ResetCameraClippingRange()
    w.Render()
    f = vtk.vtkWindowToImageFilter()
    f.SetInput(w)
    f.ReadFrontBufferOff()
    o = vtk.vtkPNGWriter()
    o.SetFileName(str(c.OUT / "preview.png"))
    o.SetInputConnection(f.GetOutputPort())
    o.Write()


if __name__ == "__main__":
    main()
