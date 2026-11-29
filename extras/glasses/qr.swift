// Makes a QR code PNG with macOS's own generator:  swift qr.swift "<text>" out.png
// Used by relay.py for the "join on your phone" code. Prints the text it reads back, as a check.
import Foundation
import CoreImage
import AppKit
let args = CommandLine.arguments
let text = args[1], out = args[2]
let f = CIFilter(name: "CIQRCodeGenerator")!
f.setValue(text.data(using: .utf8), forKey: "inputMessage")
f.setValue("M", forKey: "inputCorrectionLevel")
let img = f.outputImage!.transformed(by: CGAffineTransform(scaleX: 12, y: 12))
let rep = NSCIImageRep(ciImage: img)
let ns = NSImage(size: rep.size); ns.addRepresentation(rep)
let png = NSBitmapImageRep(data: ns.tiffRepresentation!)!.representation(using: .png, properties: [:])!
try! png.write(to: URL(fileURLWithPath: out))
let det = CIDetector(ofType: CIDetectorTypeQRCode, context: nil, options: nil)!
let back = det.features(in: CIImage(data: png)!).compactMap { ($0 as? CIQRCodeFeature)?.messageString }
print(back.first ?? "DECODE FAILED")
