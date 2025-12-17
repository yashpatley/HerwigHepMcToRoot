#include <TFile.h>
#include <TTree.h>
#include <fstream>
#include <string>

struct Event {
  char c;
  int eventNumber, nmpi;
  double eventScale, alphaQCD, alphaQED;
  int signalProcessId, barSigProcVtx, numVtx, barBeamPart1, barBeamPart2, nEntriesRanStateList, nEntriesWeightList;
  double listOfWeights;
};

struct Vertex {
  char c;
  int barcode, id;
  double x, y, z, ctau;
  int nOrphanIncomingParts, nOutgoingParts, nEntriesWeigthList;
};

struct Particle {
  char c;
  int barcode, pdgId;
  double px, py, pz, e, mass;
  int statusCode;
  double polTheta, polPhi;
  int barVtx, nEntriesFlowList;
};

void hepMcToRootOut() {
  // Output root file
  TFile* fRootOutput = new TFile("hepmctorootoutput.root", "recreate");
  
  // Objects to store in root tree
  int nTracks;
  float px[1000], py[1000], pz[1000], m[1000];
  int pdgCode[1000];

  // Initialize tree
  TTree* tree = new TTree("HerwigEvents", "HerwigEvents");
  tree->Branch("nTracks", &nTracks, "nTracks/I");
  tree->Branch("px", px, "px[nTracks]/F");
  tree->Branch("py", py, "py[nTracks]/F");
  tree->Branch("pz", pz, "pz[nTracks]/F");
  tree->Branch("m", m, "m[nTracks]/F");
  tree->Branch("pdgCode", pdgCode, "pdgCode[nTracks]/F");
  
  // HepMc file
  string fName = "events.fifo";
  fstream file;
  file.open(fName, ios::in);

  // Input streams
  string line, word;
  int cntr = 0;
  while (std::getline(file, line)) {
    // Read only 10 events for now
    if (cntr == 1e3) {
      break;
    }
    // Check the first entry in line for an event E
    if (line[0] != 'E') continue;
    // We have an event now
    // Object to count number of tracks in this event
    int nParticles = 0;
    // Initialize Event container to store event information
    // And bind the input line from file to istringstream object
    Event event;
    istringstream recordEvent(line);
    recordEvent >> event.c >> event.eventNumber >> event.nmpi >> event.eventScale >> event.alphaQCD >> event.alphaQED >> event.signalProcessId >> event.barSigProcVtx >> event.numVtx >> event.barBeamPart1 >> event.barBeamPart2 >> event.nEntriesRanStateList >> event.nEntriesWeightList;
    // cout << "Event: " << event.eventNumber << "\t";
    // cout << "# of vertex: " << event.numVtx << endl;
    // Read vertex and particles associated to that vertex with vertex and particle containers
    Vertex vertex;
    int vtxCntr = 0;
    while (std::getline(file, line)) {
      if (line[0] != 'V') {
	continue;
      }
      istringstream recordVertex(line);
      recordVertex >> vertex.c >> vertex.barcode >> vertex.id >> vertex.x >> vertex.y >> vertex.z >> vertex.ctau >> vertex.nOrphanIncomingParts >> vertex.nOutgoingParts >> vertex.nEntriesWeigthList;
      int nParts = vertex.nOrphanIncomingParts + vertex.nOutgoingParts;
      // Loop over particles
      Particle particle;
      int partCntr = 0;
      while (std::getline(file, line)) {
	istringstream recordParticle(line);
	recordParticle >> particle.c >> particle.barcode >> particle.pdgId >> particle.px >> particle.py >> particle.pz >> particle.e >> particle.mass >> particle.statusCode >> particle.polTheta >> particle.polPhi >> particle.barVtx >> particle.nEntriesFlowList;
	// Check status code = 1 for stable particle
	if (particle.statusCode == 1) {
	  // Write to root objects
	  px[nParticles] = particle.px;
	  py[nParticles] = particle.py;
          pz[nParticles] = particle.pz;
	  m[nParticles] = particle.mass;
	  pdgCode[nParticles] = particle.pdgId;
	  // Count total particles
	  ++nParticles;
	}
	// Increment particle counter
	++partCntr;
	if (partCntr == nParts) break;
      }
      // cout << "Out of particle loop" << endl;
      // Increment vertex counter
      ++vtxCntr;
      if (vtxCntr == event.numVtx) break;
    }
    // Get nTracks and fill tree objects
    nTracks = nParticles;
    tree->Fill();
    // cout << "Out of vertex loop" << endl;
    // Increment counter
    ++cntr;
  }
  // Change directory file
  fRootOutput->cd();
  tree->Write();
}